#ifndef CZCONFIGKEYBOARD_H
#define CZCONFIGKEYBOARD_H

#include <CZ/Settings/Settings.h>
#include <filesystem>
#include <string>
#include <vector>

/**
 * @brief The keyboard settings (System Settings > Keyboard), applied by Crystals right away.
 *
 * In `cz-crystals/keyboard.conf`, in CZPaths::Config().
 */
struct CZ::CZConfigKeyboard
{
    /// A keyboard layout (XKB layout and variant), e.g. { "latam", "" } or { "us", "intl" }.
    struct Source
    {
        std::string layout, variant;
        bool operator==(const Source &) const noexcept = default;
    };

    /// Repeats per second (0 ... 100), 0: no repeat.
    Int32 repeatRate { 32 };

    /// Milliseconds before repeating (100 ... 5000).
    Int32 repeatDelay { 500 };

    /// With several, Super+Space switches between them. Empty: not chosen, see SystemSources().
    std::vector<Source> sources;

    /// Seconds without input before the backlight turns off, 0: never.
    Int32 backlightTimeout { 0 };

    /// The layouts of @p sources as XKB wants them, separated by commas.
    static std::string Layouts(const std::vector<Source> &sources) noexcept;

    /// The variants of @p sources as XKB wants them, separated by commas.
    static std::string Variants(const std::vector<Source> &sources) noexcept;

    /// The ones XKB's lists of layouts and variants mean.
    static std::vector<Source> Sources(std::string_view layouts, std::string_view variants) noexcept;

    /// The system's ones (set with localectl). May be empty.
    static std::vector<Source> SystemSources(const std::filesystem::path &path = "/etc/X11/xorg.conf.d/00-keyboard.conf") noexcept;

    /// Where they're saved. Empty without a home.
    static std::filesystem::path FilePath() noexcept;

    /// The saved ones, the defaults for those that aren't.
    static CZConfigKeyboard Load(const std::filesystem::path &path = FilePath()) noexcept;

    /// @return false if they couldn't be written (the previous ones are kept).
    bool save(const std::filesystem::path &path = FilePath()) const noexcept;

    bool operator==(const CZConfigKeyboard &) const noexcept = default;
};

#endif // CZCONFIGKEYBOARD_H
