#include <Shared/Schedule.h>
#include <Shared/Wallpapers.h>
#include <CZ/Taskd/TDTask.h>
#include <CZ/Taskd/TDAlarm.h>
#include <CZ/Taskd/TDFileMonitor.h>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <random>

using namespace CZ;
namespace fs = std::filesystem;
using Clock = std::chrono::system_clock;

// Not time(): glibc reads the coarse clock there, a few ms behind the alarms (which would find
// their time not reached yet and set themselves to it again)
static time_t Now() noexcept
{
    return Clock::to_time_t(Clock::now());
}

/**
 * Does what Schedule::Settings says at its times (see Shared/Schedule.h): dark mode, Night Shift
 * (through Firmament's state file) and the wallpaper (desk.conf).
 *
 * Things are set when their time comes, when their schedule is changed in Settings, and when the
 * task is loaded (the session starts): changes made by hand in between stay until the next time.
 */
struct ScheduleTask
{
    explicit ScheduleTask(TDTask &task) noexcept : task(task)
    {
        appearanceAlarm.setCallback([this](TDAlarm*){ updateAppearance(true); });
        appearanceAlarm.onClockChanged = [this](TDAlarm*){ updateAppearance(false); };
        nightAlarm.setCallback([this](TDAlarm*){
            // Turned on by hand without a schedule: it's tomorrow morning
            if (settings.nightShift == Schedule::Kind::Off)
            {
                this->task.log()(CZInfo, "Night Shift: off (morning)");
                Schedule::SetNightLight(false);
            }
            else
                updateNightShift(true);
        });
        nightAlarm.onClockChanged = [this](TDAlarm*){ updateNightShift(false); };
        wallpaperAlarm.setCallback([this](TDAlarm*){ changeWallpaper(); });

        updateAppearance(true);
        updateNightShift(true);

        if (settings.changeEvery == Schedule::Settings::ChangeAtLogin && firstLoadThisSession())
            changeWallpaper();
        else
            scheduleWallpaper();
    }

    // Settings saved the schedule
    void reload() noexcept
    {
        const Schedule::Settings old { settings };
        settings = Schedule::Settings::Load();

        if (old.automaticAppearance != settings.automaticAppearance || old.appearance != settings.appearance ||
            old.lightAt != settings.lightAt || old.darkAt != settings.darkAt)
            updateAppearance(true);

        if (old.nightShift != settings.nightShift || old.nightFrom != settings.nightFrom || old.nightTo != settings.nightTo)
            updateNightShift(true);

        if (old.changeEvery != settings.changeEvery)
            scheduleWallpaper();
    }

    /* ------------------------------------- Dark mode ------------------------------------- */

    void updateAppearance(bool set) noexcept
    {
        if (!settings.automaticAppearance)
        {
            appearanceAlarm.stop();
            return;
        }

        // Dark from the dark time to the light one
        const auto state { Schedule::At(Now(), settings.appearance, settings.darkAt, settings.lightAt) };

        if (set)
        {
            task.log()(CZInfo, "Appearance: {}", state.on ? "dark" : "light");
            Schedule::SetDarkMode(state.on);
        }

        appearanceAlarm.start(Clock::from_time_t(state.next));
    }

    /* ------------------------------------ Night Shift ------------------------------------ */

    void updateNightShift(bool set) noexcept
    {
        const time_t now { Now() };

        // No schedule: on until tomorrow morning if it was turned on by hand
        if (settings.nightShift == Schedule::Kind::Off)
        {
            if (!Schedule::NightLightOn())
            {
                nightAlarm.stop();
                return;
            }

            // Already armed for this morning: keep it (writes of the file call this again)
            if (nightAlarm.running() && Clock::to_time_t(nightAlarm.time()) > now)
                return;

            nightAlarm.start(Clock::from_time_t(Schedule::At(now, Schedule::Kind::Custom, settings.nightTo, settings.nightTo + 1).next));
            return;
        }

        const auto state { Schedule::At(now, settings.nightShift, settings.nightFrom, settings.nightTo) };

        if (set && Schedule::NightLightOn() != state.on)
        {
            task.log()(CZInfo, "Night Shift: {}", state.on ? "on" : "off");
            Schedule::SetNightLight(state.on);
        }

        nightAlarm.start(Clock::from_time_t(state.next));
    }

    // Turned on or off by hand (or by this task)
    void nightLightChanged() noexcept
    {
        if (settings.nightShift != Schedule::Kind::Off)
            return;

        // Turned off: nothing to turn off tomorrow
        if (!Schedule::NightLightOn())
            nightAlarm.stop();
        else
            updateNightShift(false);
    }

    /* ------------------------------------- Wallpaper ------------------------------------- */

    // The first time it's loaded since the user logged in ($XDG_RUNTIME_DIR lasts as long as the user's sessions)
    bool firstLoadThisSession() const noexcept
    {
        const char *runtime { getenv("XDG_RUNTIME_DIR") };

        if (!runtime || !*runtime)
            return false;

        const fs::path marker { fs::path(runtime) / "cz-settings-schedule-session" };
        std::error_code ec;

        if (fs::exists(marker, ec))
            return false;

        std::ofstream { marker };
        return true;
    }

    fs::path lastChangeFile() const noexcept { return task.stateDir() / "wallpaper-changed"; }

    time_t lastChange() const noexcept
    {
        std::ifstream f { lastChangeFile() };
        long long t { 0 };
        f >> t;
        return time_t(t);
    }

    void scheduleWallpaper() noexcept
    {
        if (settings.changeEvery <= 0)
        {
            wallpaperAlarm.stop();
            return;
        }

        time_t last { lastChange() };
        const time_t now { Now() };

        // Counted from when it was turned on
        if (last <= 0 || last > now)
        {
            last = now;
            std::ofstream { lastChangeFile() } << now << '\n';
        }

        wallpaperAlarm.start(Clock::from_time_t(std::max(now, last + settings.changeEvery)));
    }

    // To another wallpaper of the folder of the current one
    void changeWallpaper() noexcept
    {
        std::ofstream { lastChangeFile() } << Now() << '\n';
        scheduleWallpaper();

        const fs::path current { Schedule::DeskPicture() };

        if (current.empty())
        {
            task.log()(CZWarning, "Wallpaper: no picture to change (the desktop shows the default one or a color)");
            return;
        }

        std::vector<Wallpaper> all { Wallpapers::Scan(current.parent_path()) };

        if (all.size() < 2)
            return;

        const auto it { std::find_if(all.begin(), all.end(), [&](const Wallpaper &w){ return w.day == current || w.night == current; }) };
        const Wallpaper *next;

        if (settings.randomOrder)
        {
            if (it != all.end())
                all.erase(it);

            static std::mt19937 random { std::random_device{}() };
            next = &all[std::uniform_int_distribution<size_t>(0, all.size() - 1)(random)];
        }
        else
            next = it == all.end() || it + 1 == all.end() ? &all.front() : &*(it + 1);

        task.log()(CZInfo, "Wallpaper: {}", next->day.string());
        Schedule::SetDeskPicture(next->day, next->night);
    }

    TDTask &task;
    Schedule::Settings settings { Schedule::Settings::Load() };
    TDAlarm appearanceAlarm, nightAlarm, wallpaperAlarm;
    TDFileMonitor config { Schedule::File(), [this](TDFileMonitor*){ reload(); } };
    TDFileMonitor nightLight { Schedule::NightLightFile(), [this](TDFileMonitor*){ nightLightChanged(); } };
};

static bool Load(TDTask &task)
{
    task.setData(std::make_shared<ScheduleTask>(task));
    return true;
}

CZ_TASKD_TASK("org.cuarzo.Settings.Schedule", "Dark mode, Night Shift and the wallpaper at their times", Load, nullptr);
