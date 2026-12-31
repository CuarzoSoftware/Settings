#include <CZ/Core/Utils/CZConfigFile.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Settings/CZConfigWindows.h>

using namespace CZ;

std::filesystem::path CZConfigWindows::FilePath() noexcept
{
    return CZConfigFile::Path("cz-crystals", "windows.conf");
}

CZConfigWindows CZConfigWindows::Load(const std::filesystem::path &path) noexcept
{
    CZConfigWindows s;

    CZConfigFile::Read(path, [&s](std::string_view, std::string_view key, const std::string &value) {
        if (key == "EdgeTiling")
            s.edgeTiling = CZConfigFile::Bool(value);
        else if (key == "MenuBarFill")
            s.menuBarFill = CZConfigFile::Bool(value);
        else if (key == "AltTiling")
            s.altTiling = CZConfigFile::Bool(value);
        else if (key == "Margins")
            s.margins = CZConfigFile::Bool(value);
        else if (key == "Tabs")
            s.tabs = CZConfigFile::Bool(value);
    });

    return s;
}

bool CZConfigWindows::save(const std::filesystem::path &path) const noexcept
{
    return !path.empty() && CZFileUtils::Write(path,
        "# Written by System Settings (Desktop & Dock), applied by Crystals\n"
        "[Windows]\n"
        "EdgeTiling=" + std::string(CZConfigFile::Text(edgeTiling)) + "\n"
        "MenuBarFill=" + CZConfigFile::Text(menuBarFill) + "\n"
        "AltTiling=" + CZConfigFile::Text(altTiling) + "\n"
        "Margins=" + CZConfigFile::Text(margins) + "\n"
        "Tabs=" + CZConfigFile::Text(tabs) + "\n");
}
