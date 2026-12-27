#include <Backend/Tablet.h>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string_view>

using namespace CZ;
using Action = TabletSettings::Action;

static constexpr std::string_view PadPrefix { "PadButton" };

static constexpr std::pair<const char*, Action::Type> ActionNames[]
{
    { "App", Action::App },
    { "RightClick", Action::RightClick },
    { "MiddleClick", Action::MiddleClick },
    { "Expose", Action::Expose },
    { "ShowDesktop", Action::ShowDesktop },
    { "Launchpad", Action::Launchpad },
    { "Keys", Action::Keys },
    { "None", Action::None }
};

static std::string Trim(const std::string &s) noexcept
{
    const auto b { s.find_first_not_of(" \t\r\n") };

    if (b == std::string::npos)
        return {};

    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

// What isn't known is left as it is
static void ParseAction(const std::string &value, Action &action) noexcept
{
    std::istringstream words { value };
    std::string name;
    words >> name;

    for (const auto &[text, type] : ActionNames)
    {
        if (name != text)
            continue;

        action = { type, {} };

        if (type == Action::Keys)
            for (UInt32 code; words >> code;)
                action.keys.emplace_back(code);
    }
}

static std::string ToString(const Action &action) noexcept
{
    std::string str;

    for (const auto &[text, type] : ActionNames)
        if (type == action.type)
            str = text;

    for (UInt32 code : action.keys)
        str += " " + std::to_string(code);

    return str;
}

std::filesystem::path TabletSettings::FilePath() noexcept
{
    std::filesystem::path dir;

    if (const char *config { getenv("XDG_CONFIG_HOME") }; config && config[0] == '/')
        dir = config;
    else if (const char *home { getenv("HOME") })
        dir = std::filesystem::path(home) / ".config";
    else
        return {};

    return dir / "cz-crystals" / "tablet.conf";
}

TabletSettings TabletSettings::Load() noexcept
{
    TabletSettings s;
    std::ifstream file { FilePath() };
    std::string line;

    while (std::getline(file, line))
    {
        const auto eq { line.find('=') };

        if (line.empty() || line[0] == '#' || line[0] == '[' || eq == std::string::npos)
            continue;

        const std::string key { Trim(line.substr(0, eq)) }, value { Trim(line.substr(eq + 1)) };

        if (key == "Display")
            s.display = value;
        else if (key == "KeepProportions")
            s.keepProportions = value == "true" || value == "1";
        else if (key == "TipFeel")
            s.tipFeel = std::clamp(std::atof(value.c_str()), -1., 1.);
        else if (key == "LowerButton")
            ParseAction(value, s.lowerButton);
        else if (key == "UpperButton")
            ParseAction(value, s.upperButton);
        else if (key.starts_with(PadPrefix))
        {
            const int number { std::atoi(key.c_str() + PadPrefix.size()) };

            if (number > 0)
                ParseAction(value, s.padButtons[UInt32(number - 1)]);
        }
    }

    return s;
}

void TabletSettings::save() const noexcept
{
    const auto path { FilePath() };

    if (path.empty())
        return;

    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);

    // Written aside and renamed: Crystals (watching it) never reads half of it
    const auto tmp { std::filesystem::path(path).concat(".tmp") };

    {
        std::ofstream file { tmp, std::ios::trunc };

        if (!file)
            return;

        file << "# Written by System Settings (Tablet), applied by Crystals\n"
             << "[Tablet]\n"
             << "Display=" << display << "\n"
             << "KeepProportions=" << (keepProportions ? "true" : "false") << "\n"
             << "TipFeel=" << tipFeel << "\n"
             << "LowerButton=" << ToString(lowerButton) << "\n"
             << "UpperButton=" << ToString(upperButton) << "\n";

        for (const auto &[index, action] : padButtons)
            file << PadPrefix << index + 1 << "=" << ToString(action) << "\n";
    }

    std::filesystem::rename(tmp, path, ec);
}
