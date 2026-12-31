#include <CZ/Core/Utils/CZConfigFile.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Core/Utils/CZStringUtils.h>
#include <CZ/Settings/CZConfigKeyboard.h>
#include <format>

using namespace CZ;

static std::string Join(const std::vector<CZConfigKeyboard::Source> &sources, std::string CZConfigKeyboard::Source::*member) noexcept
{
    std::string out;

    for (size_t i = 0; i < sources.size(); i++)
        out += (i ? "," : "") + sources[i].*member;

    return out;
}

std::string CZConfigKeyboard::Layouts(const std::vector<Source> &sources) noexcept
{
    return Join(sources, &Source::layout);
}

std::string CZConfigKeyboard::Variants(const std::vector<Source> &sources) noexcept
{
    return Join(sources, &Source::variant);
}

std::vector<CZConfigKeyboard::Source> CZConfigKeyboard::Sources(std::string_view layouts, std::string_view variants) noexcept
{
    std::vector<Source> sources;
    const auto l { CZStringUtils::Split(layouts, ',') }, v { CZStringUtils::Split(variants, ',') };

    for (size_t i = 0; i < l.size(); i++)
        if (const std::string layout { CZStringUtils::Trim(l[i]) }; !layout.empty())
            sources.push_back({ layout, i < v.size() ? CZStringUtils::Trim(v[i]) : "" });

    return sources;
}

std::vector<CZConfigKeyboard::Source> CZConfigKeyboard::SystemSources(const std::filesystem::path &path) noexcept
{
    // Option "XkbLayout" "latam,us" / Option "XkbVariant" ",intl"
    const std::string text { CZFileUtils::Read(path).value_or("") };
    std::string layouts, variants;

    for (const std::string &line : CZStringUtils::Split(text, '\n'))
    {
        const auto last { line.rfind('"') };
        const auto first { last == std::string::npos || last == 0 ? std::string::npos : line.rfind('"', last - 1) };
        const std::string value { first == std::string::npos ? "" : line.substr(first + 1, last - first - 1) };

        if (line.find("\"XkbLayout\"") != std::string::npos)
            layouts = value;
        else if (line.find("\"XkbVariant\"") != std::string::npos)
            variants = value;
    }

    return Sources(layouts, variants);
}

std::filesystem::path CZConfigKeyboard::FilePath() noexcept
{
    return CZConfigFile::Path("cz-crystals", "keyboard.conf");
}

CZConfigKeyboard CZConfigKeyboard::Load(const std::filesystem::path &path) noexcept
{
    CZConfigKeyboard s;

    std::string layouts, variants;

    CZConfigFile::Read(path, [&](std::string_view, std::string_view key, const std::string &value) {
        if (key == "RepeatRate")
            s.repeatRate = CZConfigFile::Number(value, 0, 100, s.repeatRate);
        else if (key == "RepeatDelay")
            s.repeatDelay = CZConfigFile::Number(value, 100, 5000, s.repeatDelay);
        else if (key == "Layouts")
            layouts = value;
        else if (key == "Variants")
            variants = value;
        else if (key == "BacklightTimeout")
            s.backlightTimeout = CZConfigFile::Number(value, 0, INT32_MAX, s.backlightTimeout);
    });

    s.sources = Sources(layouts, variants);

    return s;
}

bool CZConfigKeyboard::save(const std::filesystem::path &path) const noexcept
{
    return !path.empty() && CZFileUtils::Write(path,
        "# Written by System Settings (Keyboard), applied by Crystals\n"
        "[Keyboard]\n"
        "RepeatRate=" + std::format("{}", repeatRate) + "\n"
        "RepeatDelay=" + std::format("{}", repeatDelay) + "\n"
        "Layouts=" + Layouts(sources) + "\n"
        "Variants=" + Variants(sources) + "\n"
        "BacklightTimeout=" + std::format("{}", backlightTimeout) + "\n");
}
