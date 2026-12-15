#include <Backend/AppNames.h>
#include <CZ/XDG/XDGDesktopEntry.h>
#include <filesystem>
#include <sstream>
#include <vector>

using namespace CZ;

std::string AppName(const std::string &appId) noexcept
{
    if (appId.empty() || appId.find('/') != std::string::npos)
        return appId;

    // $XDG_DATA_HOME first, then $XDG_DATA_DIRS
    std::vector<std::filesystem::path> dirs;

    if (const char *data { getenv("XDG_DATA_HOME") }; data && data[0] == '/')
        dirs.emplace_back(data);
    else if (const char *home { getenv("HOME") })
        dirs.emplace_back(std::filesystem::path(home) / ".local" / "share");

    const char *dataDirs { getenv("XDG_DATA_DIRS") };
    std::istringstream list { dataDirs && dataDirs[0] ? dataDirs : "/usr/local/share:/usr/share" };

    for (std::string dir; std::getline(list, dir, ':');)
        if (!dir.empty())
            dirs.emplace_back(dir);

    std::error_code ec;

    for (const auto &dir : dirs)
    {
        const auto path { dir / "applications" / (appId + ".desktop") };

        if (!std::filesystem::exists(path, ec))
            continue;

        if (auto entry { XDGDesktopEntry::Load(path) }; entry && !entry->name.empty())
            return entry->name;
    }

    return appId;
}
