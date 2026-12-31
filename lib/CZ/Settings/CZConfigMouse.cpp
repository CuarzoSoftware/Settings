#include <CZ/Core/Utils/CZConfigFile.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Settings/CZConfigMouse.h>
#include <format>

using namespace CZ;

std::filesystem::path CZConfigMouse::FilePath() noexcept
{
    return CZConfigFile::Path("cz-crystals", "mouse.conf");
}

CZConfigMouse CZConfigMouse::Load(const std::filesystem::path &path) noexcept
{
    CZConfigMouse s;

    CZConfigFile::Read(path, [&s](std::string_view, std::string_view key, const std::string &value) {
        if (key == "TrackingSpeed")
            s.trackingSpeed = CZConfigFile::Number(value, -1., 1., s.trackingSpeed);
        else if (key == "NaturalScrolling")
            s.naturalScrolling = CZConfigFile::Bool(value);
        else if (key == "DoubleClickMs")
            s.doubleClickMs = CZConfigFile::Number(value, 100, 5000, s.doubleClickMs);
        else if (key == "ScrollSpeed")
            s.scrollSpeed = CZConfigFile::Number(value, 0.25, 4., s.scrollSpeed);
    });

    return s;
}

bool CZConfigMouse::save(const std::filesystem::path &path) const noexcept
{
    // No spaces around '=': other toolkits' plugins look for "DoubleClickMs="
    return !path.empty() && CZFileUtils::Write(path,
        "# Written by System Settings (Mouse), applied by Crystals and the apps\n"
        "[Mouse]\n"
        "TrackingSpeed=" + std::format("{}", trackingSpeed) + "\n"
        "NaturalScrolling=" + CZConfigFile::Text(naturalScrolling) + "\n"
        "DoubleClickMs=" + std::format("{}", doubleClickMs) + "\n"
        "ScrollSpeed=" + std::format("{}", scrollSpeed) + "\n");
}
