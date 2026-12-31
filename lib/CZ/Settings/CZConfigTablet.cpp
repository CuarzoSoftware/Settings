#include <CZ/Core/Utils/CZConfigFile.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Core/Utils/CZStringUtils.h>
#include <CZ/Settings/CZConfigTablet.h>
#include <format>

using namespace CZ;

using Action = CZConfigTablet::Action;

// As in Action::Type
static constexpr std::string_view Names[] { "App", "RightClick", "MiddleClick", "Expose", "ShowDesktop", "Launchpad", "Keys", "None" };

static std::string Text(const Action &action) noexcept
{
    std::string text { Names[action.type] };

    for (UInt32 code : action.keys)
        text += " " + std::to_string(code);

    return text;
}

// What isn't known is left as it is
static void Parse(const std::string &value, Action &action) noexcept
{
    const auto words { CZStringUtils::Split(value, ' ') };

    for (size_t type = 0; !words.empty() && type < std::size(Names); type++)
    {
        if (words[0] != Names[type])
            continue;

        action = { Action::Type(type), {} };

        // Up to KEY_MICMUTE: after them come the buttons (BTN_MISC)
        if (type == Action::Keys)
            for (size_t i = 1; i < words.size() && action.keys.size() < CZConfigTablet::MaxKeys; i++)
                if (const UInt32 code { CZConfigFile::Number<UInt32>(words[i], 0, UINT32_MAX, 0) }; code > 0 && code < 0x100)
                    action.keys.emplace_back(code);
    }
}

std::filesystem::path CZConfigTablet::FilePath() noexcept
{
    return CZConfigFile::Path("cz-crystals", "tablet.conf");
}

CZConfigTablet CZConfigTablet::Load(const std::filesystem::path &path) noexcept
{
    CZConfigTablet s;

    static constexpr std::string_view Pad { "PadButton" };

    CZConfigFile::Read(path, [&s](std::string_view, std::string_view key, const std::string &value) {
        if (key == "Display")
            s.display = value;
        else if (key == "KeepProportions")
            s.keepProportions = CZConfigFile::Bool(value);
        else if (key == "TipFeel")
            s.tipFeel = CZConfigFile::Number(value, -1., 1., s.tipFeel);
        else if (key == "LowerButton")
            Parse(value, s.lowerButton);
        else if (key == "UpperButton")
            Parse(value, s.upperButton);
        else if (key.starts_with(Pad))
        {
            if (const int number { CZConfigFile::Number(key.substr(Pad.size()), 0, INT32_MAX, 0) }; number > 0)
                Parse(value, s.padButtons[UInt32(number - 1)]);
        }
    });

    // Clicks are the pens': they're where the pen is
    for (auto &[index, action] : s.padButtons)
        if (action.type == Action::RightClick || action.type == Action::MiddleClick)
            action = {};

    return s;
}

bool CZConfigTablet::save(const std::filesystem::path &path) const noexcept
{
    std::string text {
        "# Written by System Settings (Tablet), applied by Crystals\n"
        "[Tablet]\n"
        "Display=" + display + "\n"
        "KeepProportions=" + CZConfigFile::Text(keepProportions) + "\n"
        "TipFeel=" + std::format("{}", tipFeel) + "\n"
        "LowerButton=" + Text(lowerButton) + "\n"
        "UpperButton=" + Text(upperButton) + "\n" };

    for (const auto &[index, action] : padButtons)
        text += "PadButton" + std::to_string(index + 1) + "=" + Text(action) + "\n";

    return !path.empty() && CZFileUtils::Write(path, text);
}
