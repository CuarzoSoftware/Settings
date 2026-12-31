#ifndef CZCONFIGINPUTMETHOD_H
#define CZCONFIGINPUTMETHOD_H

#include <CZ/Settings/Settings.h>
#include <filesystem>
#include <string>

/**
 * @brief The input method for typing other languages, e.g. Japanese (System Settings > Keyboard), run by
 *        cz-text-input, which applies it right away.
 *
 * In `cz-text-input/settings.conf`, in CZPaths::Config().
 */
struct CZ::CZConfigInputMethod
{
    /// Its id ("ibus", "fcitx5"), or "custom": command. Empty: none.
    std::string method;

    /// Kept while another one is chosen.
    std::string command;

    /// Where they're saved. Empty without a home.
    static std::filesystem::path FilePath() noexcept;

    /// The saved ones, the defaults for those that aren't.
    static CZConfigInputMethod Load(const std::filesystem::path &path = FilePath()) noexcept;

    /// @return false if they couldn't be written (the previous ones are kept).
    bool save(const std::filesystem::path &path = FilePath()) const noexcept;

    bool operator==(const CZConfigInputMethod &) const noexcept = default;
};

#endif // CZCONFIGINPUTMETHOD_H
