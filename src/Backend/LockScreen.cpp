#include <Backend/LockScreen.h>
#include <algorithm>
#include <climits>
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

std::filesystem::path LockScreenSettings::FilePath() noexcept
{
    std::filesystem::path dir;

    if (const char *config { getenv("XDG_CONFIG_HOME") }; config && config[0] == '/')
        dir = config;
    else if (const char *home { getenv("HOME") })
        dir = std::filesystem::path(home) / ".config";
    else
        return {};

    return dir / "cz-crystals" / "lockscreen.conf";
}

LockScreenSettings LockScreenSettings::Load() noexcept
{
    LockScreenSettings s;
    std::ifstream file { FilePath() };
    std::string line;

    while (std::getline(file, line))
    {
        const auto eq { line.find('=') };

        if (line.empty() || line[0] == '#' || line[0] == '[' || eq == std::string::npos)
            continue;

        if (Trim(line.substr(0, eq)) != "RequirePasswordAfter")
            continue;

        const std::string value { Trim(line.substr(eq + 1)) };

        if (value == "never" || value == "Never")
            s.requirePasswordAfter = Never;
        else
        {
            char *end {};
            const unsigned long seconds { std::strtoul(value.c_str(), &end, 10) };

            if (end != value.c_str() && *end == '\0')
                s.requirePasswordAfter = int(std::min<unsigned long>(seconds, INT_MAX));
        }
    }

    return s;
}

void LockScreenSettings::save() const noexcept
{
    const auto path { FilePath() };

    if (path.empty())
        return;

    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);

    // Written aside and renamed: Crystals never reads half of it
    const auto tmp { std::filesystem::path(path).concat(".tmp") };

    {
        std::ofstream file { tmp, std::ios::trunc };

        if (!file)
            return;

        file << "# Written by System Settings (Lock Screen), read by Crystals\n"
             << "[Sleep]\n"
             << "# Seconds asleep after which waking up asks for the password (0: right away), or never\n"
             << "RequirePasswordAfter=";

        if (requirePasswordAfter == Never)
            file << "never\n";
        else
            file << requirePasswordAfter << "\n";
    }

    std::filesystem::rename(tmp, path, ec);
}
