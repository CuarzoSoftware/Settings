#include <Shared/Schedule.h>
#include <CZ/Core/Utils/CZProcess.h>
#include <CZ/XDG/XDGINI.h>
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <pwd.h>
#include <sstream>
#include <unistd.h>
#include <vector>

using namespace CZ;
namespace fs = std::filesystem;

/* --------------------------------------------- Files --------------------------------------------- */

static fs::path ConfigDir() noexcept
{
    if (const char *config { getenv("XDG_CONFIG_HOME") }; config && config[0] == '/')
        return config;

    if (const char *home { getenv("HOME") }; home && home[0] == '/')
        return fs::path(home) / ".config";

    if (const passwd *pw { getpwuid(getuid()) }; pw && pw->pw_dir)
        return fs::path(pw->pw_dir) / ".config";

    return {};
}

fs::path Schedule::File() noexcept
{
    return ConfigDir() / "cz-settings" / "schedule.conf";
}

fs::path Schedule::NightLightFile() noexcept
{
    return ConfigDir() / "cz-firmament" / "night-light";
}

fs::path Schedule::DeskFile() noexcept
{
    return ConfigDir() / "cz-desk" / "desk.conf";
}

// Written next to it, then renamed over it: whoever watches it never reads half of it
static bool WriteFile(const fs::path &path, const std::string &text) noexcept
{
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    const fs::path tmp { path.string() + ".tmp" };

    {
        std::ofstream f { tmp, std::ios::trunc };

        if (!f)
            return false;

        f << text;

        if (!f.flush())
            return false;
    }

    fs::rename(tmp, path, ec);

    if (ec)
        fs::remove(tmp, ec);

    return !ec;
}

/* -------------------------------------------- Times -------------------------------------------- */

std::string Schedule::Format(Minute minute) noexcept
{
    minute = std::clamp(minute, 0, 24 * 60 - 1);
    char text[8];
    snprintf(text, sizeof(text), "%02d:%02d", minute / 60, minute % 60);
    return text;
}

std::optional<Schedule::Minute> Schedule::Parse(const std::string &input) noexcept
{
    std::string text;

    for (char c : input)
        if (!std::isspace((unsigned char)c) && c != '.')
            text += char(std::tolower((unsigned char)c));

    // 12 h
    int add { -1 };

    if (text.ends_with("am") || text.ends_with("pm"))
    {
        add = text.ends_with("pm") ? 12 : 0;
        text.resize(text.size() - 2);
    }

    int hour { 0 }, minute { 0 };
    const size_t colon { text.find_first_of(":h") };
    const auto number = [](std::string_view s, int &out) {
        return !s.empty() && std::from_chars(s.data(), s.data() + s.size(), out).ptr == s.data() + s.size();
    };

    if (colon != std::string::npos)
    {
        if (!number(std::string_view(text).substr(0, colon), hour) ||
            (colon + 1 < text.size() && !number(std::string_view(text).substr(colon + 1), minute)))
            return std::nullopt;
    }
    else if (text.size() >= 3 && text.size() <= 4) // 730, 1930
    {
        if (!number(text, hour))
            return std::nullopt;

        minute = hour % 100;
        hour /= 100;
    }
    else if (!number(text, hour))
        return std::nullopt;

    if (add >= 0)
    {
        if (hour < 1 || hour > 12)
            return std::nullopt;

        hour = hour % 12 + add;
    }

    if (hour < 0 || hour > 23 || minute < 0 || minute > 59)
        return std::nullopt;

    return hour * 60 + minute;
}

/* ------------------------------------------- Settings ------------------------------------------- */

static Schedule::Kind KindFrom(const std::string &text, Schedule::Kind fallback) noexcept
{
    if (text == "Off") return Schedule::Kind::Off;
    if (text == "Sunset") return Schedule::Kind::Sunset;
    if (text == "Custom") return Schedule::Kind::Custom;
    return fallback;
}

static const char *KindName(Schedule::Kind kind) noexcept
{
    switch (kind)
    {
    case Schedule::Kind::Off:    return "Off";
    case Schedule::Kind::Sunset: return "Sunset";
    default:                     return "Custom";
    }
}

Schedule::Settings Schedule::Settings::Load() noexcept
{
    Settings s;
    std::error_code ec;

    if (!fs::is_regular_file(File(), ec))
        return s;

    auto ini { XDGINI::LoadFile(File()) };

    if (!ini)
        return s;

    const auto get = [&](const char *group, const char *key) -> std::string {
        const auto g { ini->find(group) };

        if (g == ini->end())
            return {};

        const auto v { g->second.find(key) };
        return v == g->second.end() ? std::string() : v->second;
    };

    const auto minute = [&](const char *group, const char *key, Minute fallback) {
        return Parse(get(group, key)).value_or(fallback);
    };

    const auto integer = [&](const char *group, const char *key, int fallback) {
        const std::string text { get(group, key) };
        int value;
        return std::from_chars(text.data(), text.data() + text.size(), value).ec == std::errc() ? value : fallback;
    };

    s.automaticAppearance = get("Appearance", "Automatic") == "true";
    s.appearance = KindFrom(get("Appearance", "Schedule"), s.appearance);

    if (s.appearance == Kind::Off)
        s.appearance = Kind::Sunset;

    s.lightAt = minute("Appearance", "Light", s.lightAt);
    s.darkAt = minute("Appearance", "Dark", s.darkAt);

    s.nightShift = KindFrom(get("NightShift", "Schedule"), s.nightShift);
    s.nightFrom = minute("NightShift", "From", s.nightFrom);
    s.nightTo = minute("NightShift", "To", s.nightTo);
    s.temperature = std::clamp(integer("NightShift", "Temperature", s.temperature), WarmestTemperature, LeastWarmTemperature);

    s.changeEvery = get("Wallpaper", "ChangeEvery") == "Login" ? ChangeAtLogin : std::max(0, integer("Wallpaper", "ChangeEvery", 0));
    s.randomOrder = get("Wallpaper", "Random") != "false";
    return s;
}

bool Schedule::Settings::save() const noexcept
{
    std::ostringstream o;
    o << "[Appearance]\n"
      << "Automatic=" << (automaticAppearance ? "true" : "false") << '\n'
      << "Schedule=" << KindName(appearance) << '\n'
      << "Light=" << Format(lightAt) << '\n'
      << "Dark=" << Format(darkAt) << "\n\n"
      << "[NightShift]\n"
      << "Schedule=" << KindName(nightShift) << '\n'
      << "From=" << Format(nightFrom) << '\n'
      << "To=" << Format(nightTo) << '\n'
      << "Temperature=" << temperature << "\n\n"
      << "[Wallpaper]\n"
      << "ChangeEvery=" << (changeEvery == ChangeAtLogin ? std::string("Login") : std::to_string(changeEvery)) << '\n'
      << "Random=" << (randomOrder ? "true" : "false") << '\n';

    return WriteFile(File(), o.str());
}

/* --------------------------------------------- Sun --------------------------------------------- */

// ISO 6709: ±DDMM[SS] or ±DDDMM[SS]
static std::optional<double> Coordinate(std::string_view text, size_t degreeDigits) noexcept
{
    if (text.size() < 1 + degreeDigits + 2 || (text[0] != '+' && text[0] != '-'))
        return std::nullopt;

    const auto part = [&](size_t at, size_t n) {
        int v { 0 };
        std::from_chars(text.data() + at, text.data() + at + n, v);
        return v;
    };

    double value { part(1, degreeDigits) + part(1 + degreeDigits, 2) / 60.0 };

    if (text.size() >= 1 + degreeDigits + 4)
        value += part(3 + degreeDigits, 2) / 3600.0;

    return text[0] == '-' ? -value : value;
}

std::optional<Schedule::Place> Schedule::TimeZonePlace() noexcept
{
    // The zone: TZ, or what /etc/localtime links to (…/zoneinfo/America/Santiago)
    std::string zone;

    if (const char *tz { getenv("TZ") }; tz && *tz)
        zone = tz[0] == ':' ? tz + 1 : tz;
    else
    {
        std::error_code ec;
        const std::string target { fs::read_symlink("/etc/localtime", ec).string() };
        const size_t at { target.find("zoneinfo/") };

        if (!ec && at != std::string::npos)
            zone = target.substr(at + 9);
    }

    if (zone.starts_with("posix/") || zone.starts_with("right/"))
        zone = zone.substr(6);

    if (zone.empty())
        return std::nullopt;

    for (const char *table : { "/usr/share/zoneinfo/zone1970.tab", "/usr/share/zoneinfo/zone.tab" })
    {
        std::ifstream f { table };

        for (std::string line; std::getline(f, line); )
        {
            if (line.empty() || line[0] == '#')
                continue;

            // codes <tab> coordinates <tab> zone [<tab> comments]
            std::vector<std::string_view> fields;
            std::string_view rest { line };

            while (fields.size() < 3)
            {
                const size_t tab { rest.find('\t') };
                fields.push_back(rest.substr(0, tab));

                if (tab == std::string_view::npos)
                    break;

                rest.remove_prefix(tab + 1);
            }

            if (fields.size() < 3 || fields[2] != zone)
                continue;

            const std::string_view c { fields[1] };
            const size_t split { c.find_first_of("+-", 1) };

            if (split == std::string_view::npos)
                break;

            const auto lat { Coordinate(c.substr(0, split), 2) }, lon { Coordinate(c.substr(split), 3) };

            if (lat && lon)
                return Place { *lat, *lon };

            break;
        }
    }

    return std::nullopt;
}

// Local time @p minute of the day @p day is in (DST included)
static time_t LocalTime(time_t day, Schedule::Minute minute, int addDays = 0) noexcept
{
    tm t {};
    localtime_r(&day, &t);
    t.tm_mday += addDays;
    t.tm_hour = 0;
    t.tm_min = minute;
    t.tm_sec = 0;
    t.tm_isdst = -1;
    return mktime(&t);
}

Schedule::SunTimes Schedule::Sun(time_t day, Place place) noexcept
{
    // The sunrise equation (as on Wikipedia), within a minute or two
    constexpr double Rad { M_PI / 180.0 };
    const time_t noon { LocalTime(day, 12 * 60) };
    const double julian { double(noon) / 86400.0 + 2440587.5 };
    const double n { std::round(julian - 2451545.0 - 0.0009) };
    const double meanNoon { n + 0.0009 - place.longitude / 360.0 };
    const double anomaly { std::fmod(357.5291 + 0.98560028 * meanNoon, 360.0) };
    const double center { 1.9148 * std::sin(anomaly * Rad) + 0.02 * std::sin(2 * anomaly * Rad) + 0.0003 * std::sin(3 * anomaly * Rad) };
    const double ecliptic { std::fmod(anomaly + center + 180.0 + 102.9372, 360.0) };
    const double transit { 2451545.0 + meanNoon + 0.0053 * std::sin(anomaly * Rad) - 0.0069 * std::sin(2 * ecliptic * Rad) };
    const double declination { std::asin(std::sin(ecliptic * Rad) * std::sin(23.4397 * Rad)) };
    const double cosHour { (std::sin(-0.833 * Rad) - std::sin(place.latitude * Rad) * std::sin(declination)) /
                           (std::cos(place.latitude * Rad) * std::cos(declination)) };

    // Polar days and nights: the sun rises and sets at noon (night all day), or a day apart (no night)
    const double hourAngle { std::acos(std::clamp(cosHour, -1.0, 1.0)) / Rad };
    const auto unix = [](double j) { return time_t(std::llround((j - 2440587.5) * 86400.0)); };
    return { unix(transit - hourAngle / 360.0), unix(transit + hourAngle / 360.0) };
}

Schedule::State Schedule::At(time_t now, Kind kind, Minute from, Minute to) noexcept
{
    if (kind == Kind::Off)
        return { false, 0 };

    const std::optional<Place> place { kind == Kind::Sunset ? TimeZonePlace() : std::nullopt };

    if (kind == Kind::Sunset && !place)
    {
        from = 19 * 60;
        to = 7 * 60;
    }

    // What starts the day before, today and tomorrow
    std::vector<std::pair<time_t, time_t>> spans;

    for (int d : { -1, 0, 1 })
    {
        const time_t day { LocalTime(now, 12 * 60, d) };

        if (place)
            spans.emplace_back(Sun(day, *place).set, Sun(LocalTime(day, 12 * 60, 1), *place).rise);
        else if (from != to)
            spans.emplace_back(LocalTime(day, from), LocalTime(day, to, to > from ? 0 : 1));
    }

    State state { false, 0 };

    for (const auto &[start, end] : spans)
    {
        if (end <= start)
            continue;

        if (now >= start && now < end)
            state.on = true;

        for (time_t t : { start, end })
            if (t > now && (state.next == 0 || t < state.next))
                state.next = t;
    }

    // Never on (e.g. the midnight sun): look again tomorrow
    if (state.next == 0)
        state.next = LocalTime(now, 0, 1);

    return state;
}

/* ------------------------------------------- Changes ------------------------------------------- */

void Schedule::SetDarkMode(bool dark) noexcept
{
    CZProcess::SpawnDetached({ "gsettings", "set", "org.gnome.desktop.interface", "color-scheme", dark ? "prefer-dark" : "default" });
}

bool Schedule::NightLightOn() noexcept
{
    std::ifstream f { NightLightFile() };
    std::string state;
    f >> state;
    return state == "on";
}

void Schedule::SetNightLight(bool on) noexcept
{
    WriteFile(NightLightFile(), on ? "on\n" : "off\n");
}

static std::vector<std::string> ReadLines(const fs::path &path) noexcept
{
    std::vector<std::string> lines;
    std::ifstream f { path };

    for (std::string line; std::getline(f, line); )
        lines.push_back(line);

    return lines;
}

static std::string Trim(std::string_view s) noexcept
{
    while (!s.empty() && std::isspace((unsigned char)s.front())) s.remove_prefix(1);
    while (!s.empty() && std::isspace((unsigned char)s.back())) s.remove_suffix(1);
    return std::string(s);
}

fs::path Schedule::DeskPicture() noexcept
{
    bool inGroup { false };

    for (const auto &line : ReadLines(DeskFile()))
    {
        const std::string t { Trim(line) };
        const size_t eq { t.find('=') };

        if (t.starts_with('['))
            inGroup = t == "[Background]";
        else if (inGroup && eq != std::string::npos && Trim(std::string_view(t).substr(0, eq)) == "Picture")
            return Trim(std::string_view(t).substr(eq + 1));
    }

    return {};
}

bool Schedule::SetDeskPicture(const fs::path &day, const fs::path &night) noexcept
{
    const std::vector<std::string> lines { ReadLines(DeskFile()) };
    std::vector<std::string> out;
    bool inGroup { false }, found { false };

    const auto keyOf = [](const std::string &t) {
        const size_t eq { t.find('=') };
        return eq == std::string::npos ? std::string() : Trim(std::string_view(t).substr(0, eq));
    };

    const auto addKeys = [&] {
        out.push_back("Picture=" + day.string());

        if (!night.empty())
            out.push_back("NightPicture=" + night.string());

        out.push_back("UsePicture=true");
    };

    for (const auto &line : lines)
    {
        const std::string t { Trim(line) };

        if (t.starts_with('['))
        {
            inGroup = t == "[Background]";

            if (inGroup)
            {
                found = true;
                out.push_back(line);
                addKeys();
                continue;
            }
        }
        else if (inGroup)
        {
            const std::string key { keyOf(t) };

            if (key == "Picture" || key == "NightPicture" || key == "UsePicture")
                continue;
        }

        out.push_back(line);
    }

    if (!found)
    {
        if (!out.empty() && !out.back().empty())
            out.emplace_back();

        out.emplace_back("[Background]");
        addKeys();
    }

    std::string text;

    for (const auto &line : out)
        text += line + '\n';

    return WriteFile(DeskFile(), text);
}
