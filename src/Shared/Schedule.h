#ifndef SCHEDULE_H
#define SCHEDULE_H

#include <ctime>
#include <filesystem>
#include <optional>
#include <string>

/**
 * @brief What changes by itself at times of the day: dark mode (Appearance), Night Shift (Displays)
 *        and the wallpaper (Wallpaper).
 *
 * Settings saves it in `$XDG_CONFIG_HOME/cz-settings/schedule.conf`, and the schedule task
 * (`cz-settings-schedule`, loaded by cz-taskd) does it, even while Settings isn't running:
 *
 * @code
 * [Appearance]
 * Automatic=true       # Dark at night (else just what was chosen last)
 * Schedule=Sunset      # Or Custom
 * Light=07:00          # Custom
 * Dark=19:00
 *
 * [NightShift]
 * Schedule=Off         # Or Sunset, Custom
 * From=22:00
 * To=07:00
 * Temperature=4000     # K: also read by Firmament, which runs gammastep
 *
 * [Wallpaper]
 * ChangeEvery=0        # Seconds (0: never), or Login
 * Random=true          # Else in order
 * @endcode
 *
 * The task sets things when a time comes (and when the schedule is changed, or the session
 * starts): what the user turns on or off by hand in between (e.g. from the control panel) stays
 * until the next time, as on macOS.
 */
namespace Schedule
{
    /// When something happens.
    enum class Kind
    {
        Off,    ///< Never (Night Shift only)
        Sunset, ///< From sunset to sunrise
        Custom  ///< From one time of the day to another
    };

    /// Minutes since midnight (0 to 1439).
    using Minute = int;

    struct Settings
    {
        bool automaticAppearance { false };
        Kind appearance { Kind::Sunset };
        Minute lightAt { 7 * 60 }, darkAt { 19 * 60 };

        Kind nightShift { Kind::Off };
        Minute nightFrom { 22 * 60 }, nightTo { 7 * 60 };
        int temperature { DefaultTemperature };

        int changeEvery { 0 }; ///< Seconds, 0: never, ChangeAtLogin: when logging in
        bool randomOrder { true };

        static constexpr int ChangeAtLogin { -1 };
        static constexpr int DefaultTemperature { 4000 }, WarmestTemperature { 2700 }, LeastWarmTemperature { 5500 };

        static Settings Load() noexcept;
        bool save() const noexcept;
        bool operator==(const Settings &) const = default;
    };

    /// `$XDG_CONFIG_HOME/cz-settings/schedule.conf`
    std::filesystem::path File() noexcept;

    /// "07:30" (24 h)
    std::string Format(Minute minute) noexcept;

    /// "7:30", "07:30", "730", "7", "7:30 pm" (nullopt: not a time).
    std::optional<Minute> Parse(const std::string &text) noexcept;

    /// Where the sun rises and sets: the place of the time zone (from tzdata's zone1970.tab).
    struct Place { double latitude, longitude; };
    std::optional<Place> TimeZonePlace() noexcept;

    /// Sunrise and sunset of the day @p day is in (local), at @p place.
    struct SunTimes { time_t rise, set; };
    SunTimes Sun(time_t day, Place place) noexcept;

    /**
     * @brief Whether it's on at @p now, and the next time that changes (from @p from to @p to every
     *        day, or from sunset to sunrise: then at 19:00 to 07:00 if the time zone has no place).
     */
    struct State { bool on; time_t next; };
    State At(time_t now, Kind kind, Minute from, Minute to) noexcept;

    /* ------------------------ What the schedule changes ------------------------ */

    /// Dark mode: GNOME's color-scheme setting (read by the XDG portal, so every app follows).
    void SetDarkMode(bool dark) noexcept;

    /// Firmament's Night Shift state (`$XDG_CONFIG_HOME/cz-firmament/night-light`): it runs gammastep.
    std::filesystem::path NightLightFile() noexcept;
    bool NightLightOn() noexcept;
    void SetNightLight(bool on) noexcept;

    /// desk.conf (`$XDG_CONFIG_HOME/cz-desk/desk.conf`), as CZ::AKDesktopBackground reads it.
    std::filesystem::path DeskFile() noexcept;

    /// The picture of the desktop ([Background] Picture, an empty path if it's the default or a color).
    std::filesystem::path DeskPicture() noexcept;

    /// Sets the desktop's picture (and its night version, or none), keeping the rest of desk.conf.
    bool SetDeskPicture(const std::filesystem::path &day, const std::filesystem::path &night) noexcept;
}

#endif // SCHEDULE_H
