#include <Backend/Accessibility.h>
#include <cstdlib>
#include <fstream>
#include <string>

static std::string Trim(const std::string &s) noexcept
{
    const auto b { s.find_first_not_of(" \t\r\n") };

    if (b == std::string::npos)
        return {};

    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

std::filesystem::path AccessibilitySettings::FilePath() noexcept
{
    std::filesystem::path dir;

    if (const char *config { getenv("XDG_CONFIG_HOME") }; config && config[0] == '/')
        dir = config;
    else if (const char *home { getenv("HOME") })
        dir = std::filesystem::path(home) / ".config";
    else
        return {};

    return dir / "cz-crystals" / "accessibility.conf";
}

AccessibilitySettings AccessibilitySettings::Load() noexcept
{
    AccessibilitySettings s;
    std::ifstream file { FilePath() };
    std::string line;

    while (std::getline(file, line))
    {
        const auto eq { line.find('=') };

        if (line.empty() || line[0] == '#' || line[0] == '[' || eq == std::string::npos)
            continue;

        const std::string key { Trim(line.substr(0, eq)) }, value { Trim(line.substr(eq + 1)) };

        if (key == "ScrollZoom")
            s.scrollZoom = value == "true" || value == "1";
        else if (key == "ZoomModifier")
            s.zoomModifier = value == "Alt" ? Modifier::Alt : value == "Control" ? Modifier::Control : Modifier::Super;
        else if (key == "ReduceTransparency")
            s.reduceTransparency = value == "true" || value == "1";
        else if (key == "OnlyNewDamage")
            s.onlyNewDamage = value == "true" || value == "1";
        else if (key == "DebugShortcuts")
            s.debugShortcuts = value == "true" || value == "1";
    }

    return s;
}

void AccessibilitySettings::save() const noexcept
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

        const char *modifier { zoomModifier == Modifier::Alt ? "Alt" : zoomModifier == Modifier::Super ? "Super" : "Control" };

        file << "# Written by System Settings (Accessibility), applied by Crystals\n"
             << "[Display]\n"
             << "ReduceTransparency=" << (reduceTransparency ? "true" : "false") << "\n"
             << "[Zoom]\n"
             << "ScrollZoom=" << (scrollZoom ? "true" : "false") << "\n"
             << "ZoomModifier=" << modifier << "\n"
             << "[Debugging]\n"
             << "OnlyNewDamage=" << (onlyNewDamage ? "true" : "false") << "\n"
             << "DebugShortcuts=" << (debugShortcuts ? "true" : "false") << "\n";
    }

    std::filesystem::rename(tmp, path, ec);
}
