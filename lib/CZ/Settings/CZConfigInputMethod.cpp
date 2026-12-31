#include <CZ/Core/Utils/CZConfigFile.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Settings/CZConfigInputMethod.h>

using namespace CZ;

std::filesystem::path CZConfigInputMethod::FilePath() noexcept
{
    return CZConfigFile::Path("cz-text-input", "settings.conf");
}

CZConfigInputMethod CZConfigInputMethod::Load(const std::filesystem::path &path) noexcept
{
    CZConfigInputMethod s;

    CZConfigFile::Read(path, [&s](std::string_view, std::string_view key, const std::string &value) {
        if (key == "InputMethod")
            s.method = value;
        else if (key == "Command")
            s.command = value;
    });

    return s;
}

bool CZConfigInputMethod::save(const std::filesystem::path &path) const noexcept
{
    return !path.empty() && CZFileUtils::Write(path,
        "# Written by System Settings (Keyboard), applied by cz-text-input\n"
        "[TextInput]\n"
        "InputMethod=" + method + "\n"
        "Command=" + command + "\n");
}
