#ifndef INPUTMETHOD_H
#define INPUTMETHOD_H

#include <CZ/Settings/CZConfigInputMethod.h>
#include <string>
#include <vector>

/// The input method used to type other languages (e.g. Japanese), run by cz-text-input.
struct InputMethodSettings : CZ::CZConfigInputMethod
{
    /// One of those supported by name.
    struct Known
    {
        std::string id, name;     ///< e.g. "ibus", "IBus"
        std::string preferences;  ///< Its settings app, where languages are added. Empty if it isn't installed
    };

    static InputMethodSettings Load() noexcept { return { CZConfigInputMethod::Load() }; }

    /// The ones installed.
    static std::vector<Known> Installed() noexcept;

    /// Whether cz-text-input is installed.
    static bool Available() noexcept;
};

#endif // INPUTMETHOD_H
