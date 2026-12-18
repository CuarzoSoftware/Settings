#ifndef WALLPAPERS_H
#define WALLPAPERS_H

#include <filesystem>
#include <string>
#include <vector>

/**
 * @brief The wallpapers to choose from (Wallpaper pane): the pictures of the wallpaper folders
 *        (see CZ::AKDesktopBackground::WallpaperDirs()) and of the folders the user added.
 *
 * Two pictures with the same base name and the suffixes `_day` and `_night` (or `_light` and
 * `_dark`) are one wallpaper, shown by night in dark mode (see CZ::AKDesktopBackground::SplitName()).
 */
struct Wallpaper
{
    std::string name;            ///< Its base name, readable ("Cuarzo")
    std::filesystem::path day;   ///< The picture (by day, if it has a night one)
    std::filesystem::path night; ///< Empty: a still picture

    bool pair() const noexcept { return !night.empty(); }
    bool operator==(const Wallpaper &) const = default;
};

namespace Wallpapers
{
    /// The wallpapers in @p dir, sorted by name (in its subfolders too, down to @p depth levels).
    std::vector<Wallpaper> Scan(const std::filesystem::path &dir, int depth = 0) noexcept;

    /// Those of every wallpaper folder (the first one with a file name wins), sorted by name.
    std::vector<Wallpaper> System() noexcept;

    /// A file name made readable: "sunset-beach" is "Sunset beach".
    std::string DisplayName(const std::string &base) noexcept;

    /**
     * @brief The folders the user added (Add Folder…), in order. Saved in
     *        `$XDG_CONFIG_HOME/cz-settings/wallpapers.conf`.
     */
    std::vector<std::filesystem::path> Folders() noexcept;
    void SaveFolders(const std::vector<std::filesystem::path> &folders) noexcept;
}

#endif // WALLPAPERS_H
