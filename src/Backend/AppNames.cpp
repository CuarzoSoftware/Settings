#include <Backend/AppNames.h>
#include <CZ/XDG/XDGDesktopEntry.h>
#include <CZ/Core/Utils/CZPaths.h>
#include <filesystem>

using namespace CZ;

std::string AppName(const std::string &appId) noexcept
{
    if (appId.empty() || appId.find('/') != std::string::npos)
        return appId;

    std::error_code ec;

    for (const auto &dir : CZPaths::DataDirs())
    {
        const auto path { dir / "applications" / (appId + ".desktop") };

        if (!std::filesystem::exists(path, ec))
            continue;

        if (auto entry { XDGDesktopEntry::Load(path) }; entry && !entry->name.empty())
            return entry->name;
    }

    return appId;
}
