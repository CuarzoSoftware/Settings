#include <CZ/Core/Utils/CZConfigFile.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Settings/CZConfigTrackpad.h>
#include <format>

using namespace CZ;

std::filesystem::path CZConfigTrackpad::FilePath() noexcept
{
    return CZConfigFile::Path("cz-crystals", "trackpad.conf");
}

CZConfigTrackpad CZConfigTrackpad::Load(const std::filesystem::path &path) noexcept
{
    CZConfigTrackpad s;

    CZConfigFile::Read(path, [&s](std::string_view, std::string_view key, const std::string &value) {
        if (key == "TrackingSpeed")
            s.trackingSpeed = CZConfigFile::Number(value, -1., 1., s.trackingSpeed);
        else if (key == "SecondaryClick")
            s.secondaryClick = value == "BottomRight" ? SecondaryClick::BottomRight : SecondaryClick::TwoFingers;
        else if (key == "TapToClick")
            s.tapToClick = CZConfigFile::Bool(value);
        else if (key == "NaturalScrolling")
            s.naturalScrolling = CZConfigFile::Bool(value);
        else if (key == "DisableWhileTyping")
            s.disableWhileTyping = CZConfigFile::Bool(value);
        else if (key == "WorkspaceSwipe")
            s.workspaceSwipe = CZConfigFile::Bool(value);
        else if (key == "Expose")
            s.expose = CZConfigFile::Bool(value);
        else if (key == "ShowDesktop")
            s.showDesktop = CZConfigFile::Bool(value);
        else if (key == "Launchpad")
            s.launchpad = CZConfigFile::Bool(value);
    });

    return s;
}

bool CZConfigTrackpad::save(const std::filesystem::path &path) const noexcept
{
    return !path.empty() && CZFileUtils::Write(path,
        "# Written by System Settings (Trackpad), applied by Crystals\n"
        "[Trackpad]\n"
        "TrackingSpeed=" + std::format("{}", trackingSpeed) + "\n"
        "SecondaryClick=" + std::string(secondaryClick == SecondaryClick::BottomRight ? "BottomRight" : "TwoFingers") + "\n"
        "TapToClick=" + CZConfigFile::Text(tapToClick) + "\n"
        "NaturalScrolling=" + CZConfigFile::Text(naturalScrolling) + "\n"
        "DisableWhileTyping=" + CZConfigFile::Text(disableWhileTyping) + "\n"
        "WorkspaceSwipe=" + CZConfigFile::Text(workspaceSwipe) + "\n"
        "Expose=" + CZConfigFile::Text(expose) + "\n"
        "ShowDesktop=" + CZConfigFile::Text(showDesktop) + "\n"
        "Launchpad=" + CZConfigFile::Text(launchpad) + "\n");
}
