#include <CZ/Core/Utils/CZConfigFile.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Settings/CZConfigDisplays.h>

using namespace CZ;

bool CZConfigDisplays::oversampled(const std::string &display) const noexcept
{
    const auto it { oversampling.find(display) };
    return it == oversampling.end() || it->second;
}

std::filesystem::path CZConfigDisplays::FilePath() noexcept
{
    return CZConfigFile::Path("cz-crystals", "displays.conf");
}

CZConfigDisplays CZConfigDisplays::Load(const std::filesystem::path &path) noexcept
{
    CZConfigDisplays s;

    // Names shouldn't have a '=', but just in case
    CZConfigFile::Read(path, [&s](std::string_view group, std::string_view key, const std::string &value) {
        if (group == "Oversampling")
            s.oversampling[std::string(key)] = value != "false" && value != "0";
    }, CZConfigFile::Separator::Last);

    return s;
}

bool CZConfigDisplays::save(const std::filesystem::path &path) const noexcept
{
    std::string text { "# Written by System Settings (Displays), applied by Crystals right away\n[Oversampling]\n" };

    for (const auto &[display, enabled] : oversampling)
        text += display + "=" + CZConfigFile::Text(enabled) + "\n";

    return !path.empty() && CZFileUtils::Write(path, text);
}
