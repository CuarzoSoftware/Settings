#include <CZ/Core/Utils/CZConfigFile.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Settings/CZConfigAccessibility.h>

using namespace CZ;

std::filesystem::path CZConfigAccessibility::FilePath() noexcept
{
    return CZConfigFile::Path("cz-crystals", "accessibility.conf");
}

CZConfigAccessibility CZConfigAccessibility::Load(const std::filesystem::path &path) noexcept
{
    CZConfigAccessibility s;

    CZConfigFile::Read(path, [&s](std::string_view, std::string_view key, const std::string &value) {
        if (key == "ScrollZoom")
            s.scrollZoom = CZConfigFile::Bool(value);
        else if (key == "ZoomModifier")
            s.zoomModifier = value == "Alt" ? Modifier::Alt : value == "Control" ? Modifier::Control : Modifier::Super;
        else if (key == "ReduceTransparency")
            s.reduceTransparency = CZConfigFile::Bool(value);
        else if (key == "OnlyNewDamage")
            s.onlyNewDamage = CZConfigFile::Bool(value);
        else if (key == "DebugShortcuts")
            s.debugShortcuts = CZConfigFile::Bool(value);
    });

    return s;
}

bool CZConfigAccessibility::save(const std::filesystem::path &path) const noexcept
{
    return !path.empty() && CZFileUtils::Write(path,
        "# Written by System Settings (Accessibility), applied by Crystals\n"
        "[Display]\n"
        "ReduceTransparency=" + std::string(CZConfigFile::Text(reduceTransparency)) + "\n"
        "[Zoom]\n"
        "ScrollZoom=" + CZConfigFile::Text(scrollZoom) + "\n"
        "ZoomModifier=" + std::string(zoomModifier == Modifier::Alt ? "Alt" : zoomModifier == Modifier::Control ? "Control" : "Super") + "\n"
        "[Debugging]\n"
        "OnlyNewDamage=" + CZConfigFile::Text(onlyNewDamage) + "\n"
        "DebugShortcuts=" + CZConfigFile::Text(debugShortcuts) + "\n");
}
