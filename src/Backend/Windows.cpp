#include <Backend/Windows.h>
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

std::filesystem::path WindowSettings::FilePath() noexcept
{
    std::filesystem::path dir;

    if (const char *config { getenv("XDG_CONFIG_HOME") }; config && config[0] == '/')
        dir = config;
    else if (const char *home { getenv("HOME") })
        dir = std::filesystem::path(home) / ".config";
    else
        return {};

    return dir / "cz-crystals" / "windows.conf";
}

WindowSettings WindowSettings::Load() noexcept
{
    WindowSettings s;
    std::ifstream file { FilePath() };
    std::string line;

    while (std::getline(file, line))
    {
        const auto eq { line.find('=') };

        if (line.empty() || line[0] == '#' || line[0] == '[' || eq == std::string::npos)
            continue;

        const std::string key { Trim(line.substr(0, eq)) }, value { Trim(line.substr(eq + 1)) };
        const bool on { value == "true" || value == "1" || value == "yes" };

        if (key == "EdgeTiling")       s.edgeTiling = on;
        else if (key == "MenuBarFill") s.menuBarFill = on;
        else if (key == "AltTiling")   s.altTiling = on;
        else if (key == "Margins")     s.margins = on;
        else if (key == "Tabs")        s.tabs = on;
    }

    return s;
}

void WindowSettings::save() const noexcept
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

        const auto b = [](bool on) { return on ? "true" : "false"; };
        file << "# Written by System Settings (Desktop & Dock), applied by Crystals\n"
             << "[Windows]\n"
             << "EdgeTiling=" << b(edgeTiling) << "\n"
             << "MenuBarFill=" << b(menuBarFill) << "\n"
             << "AltTiling=" << b(altTiling) << "\n"
             << "Margins=" << b(margins) << "\n"
             << "Tabs=" << b(tabs) << "\n";
    }

    std::filesystem::rename(tmp, path, ec);
}
