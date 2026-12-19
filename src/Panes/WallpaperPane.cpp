#include <Panes/WallpaperPane.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/AK/AKScene.h>
#include <CZ/Core/Events/CZLayoutEvent.h>
#include <CZ/Core/CZTimer.h>
#include <CZ/Marco/Roles/MToplevel.h>
#include <algorithm>

using namespace CZ;

// The header's rows (a label and a pop-up button): as tall as the buttons, so both columns line up
static constexpr SkScalar RowHeight { 24.f }, RowGap { 8.f };
namespace fs = std::filesystem;
using Fit = AKPicture::Fit;
using Appearance = AKDesktopBackground::Appearance;

// Like macOS's desktop colors
static const std::pair<SkColor, const char *> Colors[] {
    { 0xFF1F4E79, "Blue" },
    { 0xFF2D6A80, "Teal" },
    { 0xFF3F7A4A, "Green" },
    { 0xFFE2B33C, "Yellow" },
    { 0xFFD9772B, "Orange" },
    { 0xFFB83A3A, "Red" },
    { 0xFF9E3069, "Magenta" },
    { 0xFF5E3E8C, "Purple" },
    { 0xFFA39E93, "Stone" },
    { 0xFFC9CACD, "Silver" },
    { 0xFF3B3B3D, "Space Gray" },
    { 0xFF000000, "Black" },
};

static SkScalar TileWidth() noexcept
{
    return WallpaperPane::TileSize.width() + WallpaperTile::RingRoom * 2.f;
}

/* ---------------------------------------- Section ----------------------------------------- */

WallpaperPane::Section::Section(WallpaperPane &pane, const std::string &titleText, std::vector<Item> &&items,
                                const fs::path &folder) noexcept :
    pane(pane), items(std::move(items)), folder(folder)
{
    box.layout().setGap(YGGutterRow, 8.f);
    titleRow.layout().setAlignItems(YGAlignCenter);
    titleRow.layout().setGap(YGGutterColumn, 8.f);
    titleRow.layout().setPadding(YGEdgeHorizontal, WallpaperTile::RingRoom);

    title.setText(titleText);
    title.setFontSize(13.f);
    title.setFontStyle(SkFontStyle(SkFontStyle::kBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant));
    spacer.layout().setFlexGrow(1.f);

    remove.setStyle(AKButton::Style::Plain);
    remove.setVisible(!folder.empty());
    remove.onClick.subscribe(&remove, [this](const CZPointerButtonEvent &){
        // Destroys this: later
        const fs::path f { this->folder };
        WallpaperPane *p { &this->pane };
        CZTimer::OneShot(0, [p, f](CZTimer*){ p->removeFolder(f); });
    });

    showAll.setStyle(AKButton::Style::Plain);
    showAll.onClick.subscribe(&showAll, [this](const CZPointerButtonEvent &){
        expanded = !expanded;
        updateRows();
    });

    grid.layout().setFlexWrap(YGWrapWrap);
    grid.layout().setGap(YGGutterColumn, TileGap);
    grid.layout().setGap(YGGutterRow, TileGap);

    for (const Item &item : this->items)
    {
        auto &tile { tiles.emplace_back(std::make_unique<WallpaperTile>(pane.m_loader, TileSize, true, &grid)) };

        switch (item.kind)
        {
        case Item::Kind::Wallpaper: tile->setPictures(item.wallpaper.day, item.wallpaper.night); break;
        case Item::Kind::Color:     tile->setColor(item.color); break;
        case Item::Kind::Custom:    tile->setCustomColor(); break;
        }

        tile->onClick = [this, &item]{ this->pane.choose(item); };
    }

    // As many as fit in a row
    grid.onLayoutChanged.subscribe(&grid, [this](const CZLayoutEvent &e){
        if (!e.changes.has(CZLayoutChangeSize))
            return;

        const size_t fit { size_t(std::max(1.f, std::floor((grid.worldRect().width() + TileGap) / (TileWidth() + TileGap)))) };

        if (fit != columns)
        {
            columns = fit;
            updateRows();
        }
    });

    columns = 5;
    updateRows();
}

void WallpaperPane::Section::updateRows() noexcept
{
    const bool more { tiles.size() > columns };

    for (size_t i = 0; i < tiles.size(); i++)
        tiles[i]->setVisible(expanded || i < columns);

    showAll.setVisible(more);
    showAll.textNode().setText(expanded ? "Show Less" : "Show All (" + std::to_string(tiles.size()) + ")");
}

/* ----------------------------------------- Pane ------------------------------------------- */

WallpaperPane::WallpaperPane() noexcept : Pane("wallpaper", "Wallpaper")
{
    // The preview, its name and how it's shown beside it
    headerRow.layout().setPadding(YGEdgeAll, 12.f);
    headerRow.layout().setGap(YGGutterColumn, 16.f);
    headerRow.layout().setAlignItems(YGAlignCenter);

    // As tall as the rows beside it (the same margin left, above and below), in the screen's proportions
    preview.layout().setWidthAuto();
    preview.layout().setHeightAuto();
    preview.layout().setAlignSelf(YGAlignStretch);
    preview.layout().setAspectRatio(PreviewSize.width() / PreviewSize.height());
    preview.layout().setMinHeight(100.f);
    headerTexts.layout().setGap(YGGutterRow, 10.f);
    headerTexts.layout().setFlexShrink(1.f);

    name.setFontSize(13.f);
    name.setFontStyle(SkFontStyle(SkFontStyle::kSemiBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant));

    controls.layout().setGap(YGGutterColumn, 12.f);
    labels.layout().setGap(YGGutterRow, RowGap);
    values.layout().setGap(YGGutterRow, RowGap);

    for (AKText *label : { &appearanceLabel, &fitLabel, &colorLabel, &changeLabel })
        label->setFontSize(13.f);

    for (AKContainer *row : { &appearanceLabelRow, &fitLabelRow, &colorLabelRow, &changeLabelRow,
                              &appearanceRow, &fitRow, &colorRow, &changeRow })
    {
        row->layout().setHeight(RowHeight);
        row->layout().setAlignItems(YGAlignCenter);
        row->layout().setGap(YGGutterColumn, 10.f);
    }
    colorWell.setShowsAlpha(false);

    appearance.onSelected.subscribe(this, [this](size_t i){
        m_bg.appearance = i == 1 ? Appearance::Day : i == 2 ? Appearance::Night : Appearance::Automatic;
        save();
    });

    fit.onSelected.subscribe(this, [this](size_t i){
        m_bg.fit = i == 1 ? Fit::Contain : i == 2 ? Fit::Fill : Fit::Cover;
        save();
    });

    // The color around a fitted picture, or the whole desktop's
    colorWell.onColorChanged.subscribe(this, [this](const SkColor4f &color){
        m_bg.color = color.makeOpaque().toSkColor();
        save();
    });

    // Another picture of the same folder now and then (Settings' schedule task changes it)

    changeEvery.onSelected.subscribe(this, [this](size_t i){
        static constexpr int Seconds[] { 0, Schedule::Settings::ChangeAtLogin, 5 * 60, 15 * 60, 30 * 60, 60 * 60, 24 * 60 * 60 };
        m_schedule = Schedule::Settings::Load();
        m_schedule.changeEvery = Seconds[std::min(i, std::size(Seconds) - 1)];
        m_schedule.save();

        // The task reads the picture from desk.conf: the default one has no key there until saved
        if (m_schedule.changeEvery != 0)
            m_bg.save();

        refresh();
    });

    randomOrder.onToggled.subscribe(this, [this](bool on){
        m_schedule = Schedule::Settings::Load();
        m_schedule.randomOrder = on;
        m_schedule.save();
    });

    sections.layout().setGap(YGGutterRow, 22.f);

    footer.layout().setJustifyContent(YGJustifyFlexEnd);
    addFolder.setStyle(AKButton::Style::Plain);
    addFolder.onClick.subscribe(this, [this](const CZPointerButtonEvent &){
        MFileChooser::Options options;
        options.title = "Add Folder";
        options.acceptLabel = "Choose";
        options.directory = true;

        m_chooser.open(window(), options, [this](const std::vector<fs::path> &files, size_t){
            if (files.empty())
                return;

            for (const auto &file : files)
                if (std::find(m_folders.begin(), m_folders.end(), file) == m_folders.end())
                    m_folders.push_back(file);

            Wallpapers::SaveFolders(m_folders);
            load();
        });
    });

    load();
}

WallpaperPane::~WallpaperPane() noexcept
{
    // Before the loader (it may still deliver to them)
    m_sections.clear();
}

void WallpaperPane::paneShown() noexcept
{
    load();
}

MToplevel *WallpaperPane::window() const noexcept
{
    return scene() ? dynamic_cast<MToplevel*>(scene()->window()) : nullptr;
}

void WallpaperPane::load() noexcept
{
    m_bg = AKDesktopBackground::Load();
    m_schedule = Schedule::Settings::Load();

    auto system { Wallpapers::System(AKDesktopBackground::WallpaperDirs()) };
    auto folders { Wallpapers::Folders() };
    std::vector<std::vector<Wallpaper>> folderWallpapers;

    for (const auto &folder : folders)
        folderWallpapers.push_back(Wallpapers::Scan(folder));

    // The thumbnails are made again only if what's there changed
    if (m_sections.empty() || system != m_system || folders != m_folders || folderWallpapers != m_folderWallpapers)
    {
        m_system = std::move(system);
        m_folders = std::move(folders);
        m_folderWallpapers = std::move(folderWallpapers);
        rebuild();
    }

    refresh();
}

void WallpaperPane::rebuild() noexcept
{
    m_sections.clear();

    const auto add = [this](const std::string &title, std::vector<Item> &&items, const fs::path &folder = {}) {
        if (items.empty() && folder.empty())
            return;

        auto &s { m_sections.emplace_back(std::make_unique<Section>(*this, title, std::move(items), folder)) };
        s->box.setParent(&sections);
    };

    std::vector<Item> pairs, pictures;

    for (const auto &w : m_system)
        (w.pair() ? pairs : pictures).push_back({ Item::Kind::Wallpaper, w, 0, w.name });

    add("Light and Dark Wallpapers", std::move(pairs));
    add("Pictures", std::move(pictures));

    for (size_t i = 0; i < m_folders.size(); i++)
    {
        std::vector<Item> items;

        for (const auto &w : m_folderWallpapers[i])
            items.push_back({ Item::Kind::Wallpaper, w, 0, w.name });

        add(m_folders[i].filename().empty() ? m_folders[i].string() : m_folders[i].filename().string(), std::move(items), m_folders[i]);
    }

    std::vector<Item> colors;

    for (const auto &[color, colorName] : Colors)
        colors.push_back({ Item::Kind::Color, {}, color, colorName });

    colors.push_back({ Item::Kind::Custom, {}, 0, "Custom Color" });
    add("Colors", std::move(colors));
}

bool WallpaperPane::isSelected(const Item &item) const noexcept
{
    switch (item.kind)
    {
    case Item::Kind::Wallpaper:
        return m_bg.usePicture && item.wallpaper.day == m_bg.dayPicture && item.wallpaper.night == m_bg.nightPicture;
    case Item::Kind::Color:
        return !m_bg.usePicture && (item.color | 0xFF000000) == (m_bg.color | 0xFF000000);
    case Item::Kind::Custom:
        return !m_bg.usePicture && std::none_of(std::begin(Colors), std::end(Colors),
            [this](const auto &c){ return (c.first | 0xFF000000) == (m_bg.color | 0xFF000000); });
    }

    return false;
}

std::string WallpaperPane::currentName() const noexcept
{
    if (!m_bg.usePicture)
    {
        for (const auto &[color, colorName] : Colors)
            if ((color | 0xFF000000) == (m_bg.color | 0xFF000000))
                return colorName;

        return "Custom Color";
    }

    for (const auto *list : { &m_system })
        for (const auto &w : *list)
            if (w.day == m_bg.dayPicture)
                return w.name;

    for (const auto &list : m_folderWallpapers)
        for (const auto &w : list)
            if (w.day == m_bg.dayPicture)
                return w.name;

    // Desk's copy of a picture chosen there (see its Settings::StorePicture())
    if (m_bg.dayPicture.parent_path() == AKDesktopBackground::SettingsPath().parent_path() && m_bg.dayPicture.stem() == "wallpaper")
        return "Desktop Picture";

    return Wallpapers::DisplayName(AKDesktopBackground::SplitName(m_bg.dayPicture).first);
}

// A row of the header: its label and what it's for
static void show(AKContainer &label, AKContainer &row, bool visible) noexcept
{
    label.setVisible(visible);
    row.setVisible(visible);
}

void WallpaperPane::refresh() noexcept
{
    const fs::path shown { m_bg.usePicture ? AKDesktopBackground::PictureFor(m_bg.dayPicture, m_bg.nightPicture, m_bg.appearance, colorScheme()) : fs::path() };
    preview.setPreview(shown, m_bg.fit, m_bg.color);
    name.setText(currentName());

    const bool pair { m_bg.usePicture && !m_bg.nightPicture.empty() };
    show(appearanceLabelRow, appearanceRow, pair);
    appearance.setSelectedIndex(m_bg.appearance == Appearance::Day ? 1 : m_bg.appearance == Appearance::Night ? 2 : 0);

    // Pictures: how they're fitted (and the color around them, when it shows)
    show(fitLabelRow, fitRow, m_bg.usePicture);
    fit.setSelectedIndex(m_bg.fit == Fit::Contain ? 1 : m_bg.fit == Fit::Fill ? 2 : 0);
    show(colorLabelRow, colorRow, !m_bg.usePicture || m_bg.fit == Fit::Contain);
    colorWell.setColor(SkColor4f::FromColor(m_bg.color | 0xFF000000));

    show(changeLabelRow, changeRow, m_bg.usePicture);

    switch (m_schedule.changeEvery)
    {
    case 0:                                       changeEvery.setSelectedIndex(0); break;
    case Schedule::Settings::ChangeAtLogin:       changeEvery.setSelectedIndex(1); break;
    case 5 * 60:                                  changeEvery.setSelectedIndex(2); break;
    case 15 * 60:                                 changeEvery.setSelectedIndex(3); break;
    case 30 * 60:                                 changeEvery.setSelectedIndex(4); break;
    case 60 * 60:                                 changeEvery.setSelectedIndex(5); break;
    default:                                      changeEvery.setSelectedIndex(6); break;
    }

    randomOrder.setChecked(m_schedule.randomOrder);
    randomOrder.setVisible(m_schedule.changeEvery != 0);

    for (auto &section : m_sections)
        for (size_t i = 0; i < section->tiles.size(); i++)
            section->tiles[i]->setSelected(isSelected(section->items[i]));
}

void WallpaperPane::save() noexcept
{
    m_bg.save();
    refresh();
}

void WallpaperPane::choose(const Item &item) noexcept
{
    switch (item.kind)
    {
    case Item::Kind::Wallpaper:
        m_bg.dayPicture = item.wallpaper.day;
        m_bg.nightPicture = item.wallpaper.night;
        m_bg.usePicture = true;

        // A pair follows the appearance at first, and is made for the whole screen
        m_bg.appearance = Appearance::Automatic;
        if (item.wallpaper.pair())
            m_bg.fit = Fit::Cover;
        break;
    case Item::Kind::Color:
        m_bg.usePicture = false;
        m_bg.color = item.color;
        break;
    case Item::Kind::Custom:
        m_bg.usePicture = false;
        save();
        colorWell.activate(); // The Colors window, for it
        return;
    }

    save();
}

void WallpaperPane::removeFolder(const fs::path &folder) noexcept
{
    std::erase(m_folders, folder);
    Wallpapers::SaveFolders(m_folders);
    load();
}
