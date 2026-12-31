#include <CZ/Core/Utils/CZConfigFile.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Settings/CZConfigLockScreen.h>
#include <climits>

using namespace CZ;

std::filesystem::path CZConfigLockScreen::FilePath() noexcept
{
    return CZConfigFile::Path("cz-crystals", "lockscreen.conf");
}

CZConfigLockScreen CZConfigLockScreen::Load(const std::filesystem::path &path) noexcept
{
    CZConfigLockScreen s;

    CZConfigFile::Read(path, [&s](std::string_view, std::string_view key, const std::string &value) {
        if (key != "RequirePasswordAfter")
            return;

        if (value == "never" || value == "Never")
            s.requirePasswordAfter = Never;
        else if (!value.empty() && value.find_first_not_of("0123456789") == std::string::npos)
            s.requirePasswordAfter = CZConfigFile::Number(value, 0, INT_MAX, INT_MAX);
    });

    return s;
}

bool CZConfigLockScreen::save(const std::filesystem::path &path) const noexcept
{
    return !path.empty() && CZFileUtils::Write(path,
        "# Written by System Settings (Lock Screen), read by Crystals\n"
        "[Sleep]\n"
        "# Seconds asleep after which waking up asks for the password (0: right away), or never\n"
        "RequirePasswordAfter=" + (requirePasswordAfter == Never ? "never" : std::to_string(requirePasswordAfter)) + "\n");
}
