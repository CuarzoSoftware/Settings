#ifndef WINDOWS_H
#define WINDOWS_H

#include <filesystem>

/**
 * @brief Window snapping and tabs.
 *
 * Stored in `$XDG_CONFIG_HOME/cz-crystals/windows.conf` (`~/.config/cz-crystals/windows.conf` by
 * default). Crystals watches it and applies it right away (see its Snapping and Tabs, keep both in
 * sync).
 */
struct WindowSettings
{
    bool edgeTiling { true };   ///< Dragging a window to a screen edge tiles it (a half, or a quarter near a corner)
    bool menuBarFill { true };  ///< Dragging a window to the menu bar fills the screen
    bool altTiling { true };    ///< Holding Alt while dragging tiles it to the half under the pointer
    bool margins { true };      ///< 8 px around and between tiled windows
    bool tabs { false };        ///< Dropping a window on another's title bar groups them as tabs

    static std::filesystem::path FilePath() noexcept;
    static WindowSettings Load() noexcept;
    void save() const noexcept;
};

#endif // WINDOWS_H
