#ifndef WALLPAPERPANE_H
#define WALLPAPERPANE_H

#include <Panes/Pane.h>
#include <Backend/ThumbnailLoader.h>
#include <Shared/Wallpapers.h>
#include <Nodes/WallpaperTile.h>
#include <CZ/AK/AKDesktopBackground.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKButton.h>
#include <CZ/AK/Nodes/AKText.h>
#include <CZ/Marco/MFileChooser.h>
#include <CZ/Marco/Nodes/MPopUpButton.h>
#include <CZ/AK/Nodes/AKCheckBox.h>
#include <Shared/Schedule.h>
#include <CZ/Marco/Nodes/MColorWell.h>
#include <memory>
#include <vector>

namespace CZ { class MToplevel; }

/**
 * @brief Wallpaper: the desktop's picture or color, laid out like macOS Ventura's.
 *
 * On top, the current one (a preview, its name) and how it's shown: for a day and night pair,
 * Automatic (the night one in dark mode), Light (Still) or Dark (Still); for a picture, how it's
 * fitted (Fill Screen, Fit to Screen with the color around it, Stretch to Fill Screen); for a color,
 * a color well. Below, a row of thumbnails per group (Show All for the rest): the light and dark
 * pairs and the pictures of the wallpaper folders (see Wallpapers), each folder the user added
 * (Add Folder…), and colors.
 *
 * Saved to Desk's settings (CZ::AKDesktopBackground::save()): the desktop, the lock screen and
 * Launchpad follow them.
 */
class WallpaperPane final : public Pane
{
    // First: the tiles use it (members are made in this order)
    ThumbnailLoader m_loader;

public:
    WallpaperPane() noexcept;
    ~WallpaperPane() noexcept;

    static constexpr SkSize PreviewSize { 240.f, 150.f }; // At most (decoded for it): as tall as the header's rows
    static constexpr SkSize TileSize { 92.f, 58.f };
    static constexpr SkScalar TileGap { 6.f };

    CZ::AKFormSection header { "", this };
    CZ::AKContainer headerRow { YGFlexDirectionRow, false, &header.card };
    WallpaperTile preview { m_loader, PreviewSize, false, &headerRow };
    CZ::AKContainer headerTexts { YGFlexDirectionColumn, false, &headerRow };
    CZ::AKText name { "", &headerTexts };

    // Two columns: the labels, and what they're for (all at the same x, past the widest label).
    // The rows of both have the same height, so they line up.
    CZ::AKContainer controls { YGFlexDirectionRow, false, &headerTexts };
    CZ::AKContainer labels { YGFlexDirectionColumn, false, &controls };
    CZ::AKContainer values { YGFlexDirectionColumn, false, &controls };

    CZ::AKContainer appearanceLabelRow { YGFlexDirectionRow, false, &labels };
    CZ::AKText appearanceLabel { "Appearance:", &appearanceLabelRow };
    CZ::AKContainer appearanceRow { YGFlexDirectionRow, false, &values };
    CZ::MPopUpButton appearance { { "Automatic", "Light (Still)", "Dark (Still)" }, &appearanceRow };

    CZ::AKContainer fitLabelRow { YGFlexDirectionRow, false, &labels };
    CZ::AKText fitLabel { "Display Mode:", &fitLabelRow };
    CZ::AKContainer fitRow { YGFlexDirectionRow, false, &values };
    CZ::MPopUpButton fit { { "Fill Screen", "Fit to Screen", "Stretch to Fill Screen" }, &fitRow };

    CZ::AKContainer colorLabelRow { YGFlexDirectionRow, false, &labels };
    CZ::AKText colorLabel { "Color:", &colorLabelRow };
    CZ::AKContainer colorRow { YGFlexDirectionRow, false, &values };
    CZ::MColorWell colorWell { SkColors::kBlack, &colorRow };

    CZ::AKContainer changeLabelRow { YGFlexDirectionRow, false, &labels };
    CZ::AKText changeLabel { "Change Picture:", &changeLabelRow };
    CZ::AKContainer changeRow { YGFlexDirectionRow, false, &values };
    CZ::MPopUpButton changeEvery { { "Never", "When Logging In", "Every 5 Minutes", "Every 15 Minutes", "Every 30 Minutes", "Every Hour", "Every Day" }, &changeRow };
    CZ::AKCheckBox randomOrder { "Random order", true, &changeRow };

    CZ::AKContainer sections { YGFlexDirectionColumn, false, this };

    CZ::AKContainer footer { YGFlexDirectionRow, false, this };
    CZ::AKButton addFolder { "Add Folder…", &footer };

    /// Read again: the wallpapers and the settings may have changed meanwhile.
    void paneShown() noexcept override;

private:
    /// Something to choose: a wallpaper or a color.
    struct Item
    {
        enum class Kind { Wallpaper, Color, Custom } kind { Kind::Wallpaper };
        Wallpaper wallpaper {};
        SkColor color {};
        std::string name {};
    };

    /// A group of thumbnails, one row of them until Show All.
    struct Section
    {
        Section(WallpaperPane &pane, const std::string &title, std::vector<Item> &&items, const std::filesystem::path &folder) noexcept;

        WallpaperPane &pane;
        std::vector<Item> items;
        std::filesystem::path folder; // One the user added (it can be removed)
        CZ::AKContainer box { YGFlexDirectionColumn, false };
        CZ::AKContainer titleRow { YGFlexDirectionRow, false, &box };
        CZ::AKText title { "", &titleRow };
        CZ::AKContainer spacer { YGFlexDirectionRow, false, &titleRow };
        CZ::AKButton remove { "Remove", &titleRow };
        CZ::AKButton showAll { "", &titleRow };
        CZ::AKContainer grid { YGFlexDirectionRow, false, &box };
        std::vector<std::unique_ptr<WallpaperTile>> tiles;
        size_t columns { 0 };
        bool expanded { false };

        /// Only the first row unless expanded (columns: how many fit).
        void updateRows() noexcept;
    };

    void load() noexcept;
    void rebuild() noexcept;
    void refresh() noexcept;
    Schedule::Settings m_schedule;
    void save() noexcept;
    void choose(const Item &item) noexcept;
    void removeFolder(const std::filesystem::path &folder) noexcept;
    bool isSelected(const Item &item) const noexcept;
    std::string currentName() const noexcept;
    CZ::MToplevel *window() const noexcept;

    CZ::AKDesktopBackground m_bg;
    std::vector<Wallpaper> m_system;
    std::vector<std::filesystem::path> m_folders;
    std::vector<std::vector<Wallpaper>> m_folderWallpapers;
    std::vector<std::unique_ptr<Section>> m_sections;
    CZ::MFileChooser m_chooser;
};

#endif // WALLPAPERPANE_H
