#ifndef CZCONFIGWINDOWS_H
#define CZCONFIGWINDOWS_H

#include <CZ/Settings/Settings.h>
#include <filesystem>

/**
 * @brief Window snapping and tabs (System Settings > Desktop & Dock), applied by Crystals right away.
 *
 * In `cz-crystals/windows.conf`, in CZPaths::Config().
 */
struct CZ::CZConfigWindows
{
    /// Dragging a window to a screen edge tiles it (a half, or a quarter near a corner).
    bool edgeTiling { true };

    /// Dragging a window to the menu bar fills the screen.
    bool menuBarFill { true };

    /// Holding Alt while dragging tiles it to the half under the pointer.
    bool altTiling { true };

    /// 8 px around and between tiled windows.
    bool margins { true };

    /// Dropping a window on another's title bar groups them as tabs.
    bool tabs { false };

    /// Where they're saved. Empty without a home.
    static std::filesystem::path FilePath() noexcept;

    /// The saved ones, the defaults for those that aren't.
    static CZConfigWindows Load(const std::filesystem::path &path = FilePath()) noexcept;

    /// @return false if they couldn't be written (the previous ones are kept).
    bool save(const std::filesystem::path &path = FilePath()) const noexcept;

    bool operator==(const CZConfigWindows &) const noexcept = default;
};

#endif // CZCONFIGWINDOWS_H
