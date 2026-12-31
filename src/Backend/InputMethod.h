#ifndef INPUTMETHOD_H
#define INPUTMETHOD_H

#include <filesystem>
#include <string>
#include <vector>

/**
 * @brief The input method used to type other languages (e.g. Japanese), run by cz-text-input.
 *
 * Stored in `$XDG_CONFIG_HOME/cz-text-input/settings.conf` (`~/.config/cz-text-input/settings.conf` by default).
 * cz-text-input watches it and applies changes right away (see its InputMethodRunner, keep both in sync).
 */
struct InputMethodSettings
{
    /// One of those supported by name.
    struct Known
    {
        std::string id, name;     ///< e.g. "ibus", "IBus"
        std::string preferences;  ///< Its settings app, where languages are added. Empty if it isn't installed
    };

    std::string method;  ///< Empty: none. A Known::id, or "custom": command
    std::string command; ///< Kept while another one is chosen

    static std::filesystem::path FilePath() noexcept;
    static InputMethodSettings Load() noexcept;
    void save() const noexcept;

    /// The ones installed.
    static std::vector<Known> Installed() noexcept;

    /// Whether cz-text-input is installed.
    static bool Available() noexcept;
};

#endif // INPUTMETHOD_H
