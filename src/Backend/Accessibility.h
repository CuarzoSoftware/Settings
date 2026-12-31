#ifndef ACCESSIBILITY_H
#define ACCESSIBILITY_H

#include <filesystem>

/**
 * @brief The accessibility settings.
 *
 * Stored in `$XDG_CONFIG_HOME/cz-crystals/accessibility.conf` (`~/.config/cz-crystals/accessibility.conf`
 * by default). Crystals watches it and applies them right away (see its AccessibilitySettings, keep
 * both in sync).
 */
struct AccessibilitySettings
{
    enum class Modifier { Control, Alt, Super };

    bool scrollZoom { false };                 ///< Scrolling while holding zoomModifier zooms the screen
    Modifier zoomModifier { Modifier::Super };
    bool reduceTransparency { false };         ///< Apps get no background blur: menus, bars and sidebars are opaque
    bool onlyNewDamage { false };              ///< Debugging: over black, only what changed in each frame is rendered
    bool debugShortcuts { true };              ///< Debugging: Crystals' shortcuts for development (Ctrl+Shift+Esc quits it...)

    static std::filesystem::path FilePath() noexcept;
    static AccessibilitySettings Load() noexcept;
    void save() const noexcept;
};

#endif // ACCESSIBILITY_H
