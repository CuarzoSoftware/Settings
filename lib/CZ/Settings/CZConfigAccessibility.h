#ifndef CZCONFIGACCESSIBILITY_H
#define CZCONFIGACCESSIBILITY_H

#include <CZ/Settings/Settings.h>
#include <filesystem>

/**
 * @brief The accessibility settings (System Settings > Accessibility), applied by Crystals right away.
 *
 * In `cz-crystals/accessibility.conf`, in CZPaths::Config().
 */
struct CZ::CZConfigAccessibility
{
    enum class Modifier { Control, Alt, Super };

    /// Scrolling while holding zoomModifier zooms the screen.
    bool scrollZoom { false };
    Modifier zoomModifier { Modifier::Super };

    /// Apps get no background blur: menus, bars and sidebars are opaque.
    bool reduceTransparency { false };

    /// Debugging: over black, only what changed in each frame is rendered.
    bool onlyNewDamage { false };

    /// Debugging: Crystals' shortcuts for development (Ctrl+Shift+Esc quits it...).
    bool debugShortcuts { true };

    /// Where they're saved. Empty without a home.
    static std::filesystem::path FilePath() noexcept;

    /// The saved ones, the defaults for those that aren't.
    static CZConfigAccessibility Load(const std::filesystem::path &path = FilePath()) noexcept;

    /// @return false if they couldn't be written (the previous ones are kept).
    bool save(const std::filesystem::path &path = FilePath()) const noexcept;

    bool operator==(const CZConfigAccessibility &) const noexcept = default;
};

#endif // CZCONFIGACCESSIBILITY_H
