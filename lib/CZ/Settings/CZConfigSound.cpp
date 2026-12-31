#include <CZ/Core/Utils/CZConfigFile.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Settings/CZConfigSound.h>
#include <format>

using namespace CZ;

std::filesystem::path CZConfigSound::FilePath() noexcept
{
    return CZConfigFile::Path("cz-crystals", "sound.conf");
}

CZConfigSound CZConfigSound::Load(const std::filesystem::path &path) noexcept
{
    CZConfigSound s;

    CZConfigFile::Read(path, [&s](std::string_view, std::string_view key, const std::string &value) {
        if (key == "AlertSound")
            s.sound = value;
        else if (key == "AlertDevice")
            s.device = value;
        else if (key == "AlertVolume")
            s.volume = CZConfigFile::Number(value, 0.f, 1.f, s.volume);
        else if (key == "StartupSound")
            s.startupSound = CZConfigFile::Bool(value);
        else if (key == "InterfaceSounds")
            s.interfaceSounds = CZConfigFile::Bool(value);
        else if (key == "VolumeFeedback")
            s.volumeFeedback = CZConfigFile::Bool(value);
    });

    return s;
}

bool CZConfigSound::save(const std::filesystem::path &path) const noexcept
{
    return !path.empty() && CZFileUtils::Write(path,
        "# Written by System Settings (Sound), read by Crystals\n"
        "[Sound]\n"
        "AlertSound=" + sound + "\n"
        "AlertDevice=" + device + "\n"
        "AlertVolume=" + std::format("{:.2f}", volume) + "\n"
        "StartupSound=" + CZConfigFile::Text(startupSound) + "\n"
        "InterfaceSounds=" + CZConfigFile::Text(interfaceSounds) + "\n"
        "VolumeFeedback=" + CZConfigFile::Text(volumeFeedback) + "\n");
}
