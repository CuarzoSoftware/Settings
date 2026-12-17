#include <Panes/GraphicsSection.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/XDG/XDGGPU.h>
#include <CZ/AssetBroker/ABCore.h>
#include <format>
#include <iterator>
#include <algorithm>

using namespace CZ;

/* ------------------------------------------ Notice ------------------------------------------- */

Notice::Notice(AKNode *parent) noexcept :
    AKRoundSolidColor(0x00000000, CZBorderRadius::Make(6), parent) // No fill: an orange outline
{
    setPassive();
    icon.setPassive();
    lines.setPassive();

    setStrokeColor(OrangeColor);
    setStrokeWidth(1);

    // A line of its own in its row (see GraphicsSection: rows wrap), the full width: the icon, then the text
    layout().setWidthPercent(100.f);
    layout().setFlexDirection(YGFlexDirectionRow);
    layout().setAlignItems(YGAlignCenter);
    layout().setGap(YGGutterColumn, 8.f);
    layout().setPadding(YGEdgeHorizontal, 10.f);
    layout().setPadding(YGEdgeVertical, 7.f);

    icon.setColor(OrangeColor);
    icon.layout().setFlexShrink(0.f);

    // The rest of the width (not wider: the lines are cut instead)
    lines.layout().setFlex(1.f);
    lines.layout().setMinWidth(0.f);
    lines.layout().setGap(YGGutterRow, 2.f);
    setVisible(false);
}

void Notice::setText(const std::string &str) noexcept
{
    m_lines.clear();

    for (size_t start = 0; start <= str.size() && !str.empty();)
    {
        const size_t end { std::min(str.find('\n', start), str.size()) };
        auto &line { m_lines.emplace_back(std::make_unique<AKText>(str.substr(start, end - start), &lines)) };
        line->setPassive();

        // The rows' text size and weight, cut with "…" if wider than the notice
        line->setFontSize(13.f);
        line->setTextColor(AKTheme::SystemOrange);
        line->setTruncates(true);
        line->layout().setMaxWidthPercent(100.f);
        line->layout().setFlexShrink(1.f);
        start = end + 1;
    }

    setVisible(!str.empty());
}

/* ------------------------------------------ Section ------------------------------------------ */

// Rows with a notice wrap: the notice (100% wide) goes below the label and control, spaced from them
static void AllowNotice(AKFormRow &row) noexcept
{
    row.layout().setFlexWrap(YGWrapWrap);
    row.layout().setGap(YGGutterRow, 8.f);
}

GraphicsSection::GraphicsSection(AKNode *parent) noexcept :
    AKContainer(YGFlexDirectionColumn, false, parent)
{
    layout().setGap(YGGutterRow, 8.f);
    layout().setWidthPercent(100.f);

    for (AKFormRow *row : { &gpuRow, &gapiRow, &apiRow })
        AllowNotice(*row);

    // Right below the section's title, above its rows
    restartNotice.insertBefore(&section.card);
    sharingNotice.insertBefore(&sharingSection.card);
    sharingSection.layout().setMargin(YGEdgeTop, 12.f);

    sharing.onToggled.subscribe(this, [this](bool on){
        ABCore::SetEnabled(on);
        updateSharing();
    });

    check.setStyle(AKButton::Style::Plain);
    check.onClick.subscribe(this, [this](const auto &){ checkSaved(); });

    gpu.onSelected.subscribe(this, [this](size_t i){
        // 0: Automatic, then the cards in XDGGPU::List() order
        m_settings.mainGPU = (i == 0 || i - 1 >= m_gpus.size()) ? "auto" : m_gpus[i - 1].id;
        save();
    });

    gapi.onSelected.subscribe(this, [this](size_t i){
        m_settings.graphicsAPI = i < std::size(GraphicsAPIs) ? GraphicsAPIs[i] : "auto";
        save();
    });

    buffering.onSelected.subscribe(this, [this](size_t i){
        m_settings.buffering = i == 0 ? 2 : 3;
        save();
    });

    scanout.onToggled.subscribe(this, [this](bool on){
        m_settings.directScanout = on;
        save();
    });

    api.onSelected.subscribe(this, [this](size_t i){
        m_settings.legacyAPI = i == 1;
        save();
    });

    cursor.onToggled.subscribe(this, [this](bool on){
        m_settings.legacyCursor = on;
        save();
    });

    load();
}

void GraphicsSection::load() noexcept
{
    m_settings = GraphicsSettings::Load();

    // The cards Crystals can render with: "Automatic" (the default one), then each of them
    std::vector<std::string> items { "Automatic" };
    size_t selected { 0 };
    m_gpus.clear();
    m_defaultName.clear();

    for (const auto &card : XDGGPU::List(true))
    {
        const std::string id { card.pciAddress.empty() ? card.card : card.pciAddress };
        m_gpus.push_back({ id, card.isDefault });
        items.emplace_back(card.name.empty() ? card.vendor : card.name);

        if (card.isDefault)
            m_defaultName = items.back();

        if (m_settings.mainGPU == id || m_settings.mainGPU == card.card)
            selected = m_gpus.size();
    }

    gpu.setItems(items, selected);

    // Only one card: nothing to choose
    gpuRow.setVisible(m_gpus.size() > 1);

    size_t gapiIndex { 0 };

    for (size_t i = 0; i < std::size(GraphicsAPIs); i++)
        if (m_settings.graphicsAPI == GraphicsAPIs[i])
            gapiIndex = i;

    gapi.setSelectedIndex(gapiIndex);
    buffering.setSelectedIndex(m_settings.buffering == 2 ? 0 : 1);
    scanout.setOn(m_settings.directScanout, false);
    api.setSelectedIndex(m_settings.legacyAPI ? 1 : 0);
    cursor.setOn(m_settings.legacyCursor, false);
    update();

    sharing.setOn(ABCore::Enabled(), false);
    savedRow.setSubtitle("");
    updateSharing();
}

void GraphicsSection::updateSharing() noexcept
{
    const bool enabled { ABCore::Enabled() };

    // Not recorded (a session started by an older Crystals): it shared them (the default)
    const bool session { ABCore::SessionEnabled().value_or(true) };

    sharingRow.setSubtitle(enabled
        ? "Apps use one copy of icons, shadows and wallpapers"
        : "Each app makes its own copy");

    sharingNotice.setText(enabled != session ? "Log out and back in to apply this change." : "");

    // Only while the session shares them: asking starts the service otherwise
    savedRow.setVisible(session && enabled);
}

static std::string Bytes(UInt64 bytes) noexcept
{
    if (bytes >= 1000 * 1000 * 1000)
        return std::format("{:.1f} GB", bytes / 1e9);

    if (bytes >= 1000 * 1000)
        return std::format("{:.1f} MB", bytes / 1e6);

    return std::format("{} KB", (bytes + 999) / 1000);
}

void GraphicsSection::checkSaved() noexcept
{
    const auto stats { ABCore::QueryStats() };

    if (!stats)
    {
        savedRow.setSubtitle("The service isn't running");
        return;
    }

    const UInt64 saved { stats->unsharedBytes > stats->usedBytes ? stats->unsharedBytes - stats->usedBytes : 0 };

    // e.g. "48.2 MB: 21.5 MB used instead of 69.7 MB (312 images, 7 apps)"
    savedRow.setSubtitle(std::format("{}: {} used instead of {} ({} images, {} apps)",
        Bytes(saved), Bytes(stats->usedBytes), Bytes(stats->unsharedBytes), stats->assets, stats->clients));
}

void GraphicsSection::save() noexcept
{
    m_settings.save();
    update();
}

void GraphicsSection::update() noexcept
{
    // Notices are at most ~50 characters per line (13 pt): they don't wrap, and the pane can be 480 wide

    const size_t card { gpu.selectedIndex() };
    const bool dedicated { card != 0 && card != AKPopUpButton::None && card - 1 < m_gpus.size() && !m_gpus[card - 1].isDefault };
    gpuRow.setSubtitle(card == 0 && !m_defaultName.empty() ? "Uses " + m_defaultName : "");
    gpuNotice.setText(dedicated
        ? "Not the default card: a dedicated one uses more\npower, which shortens battery life and makes the\ncomputer warmer."
        : "");

    if (m_settings.graphicsAPI == "raster")
        gapiNotice.setText("Renders on the CPU instead of the graphics card:\nanimations and large screens will be slow.");
    else if (m_settings.graphicsAPI == "vk")
        gapiNotice.setText("Vulkan support is still experimental:\nyou may see glitches or crashes.");
    else
        gapiNotice.setText("");

    bufferingRow.setSubtitle(m_settings.buffering == 3
        ? "Smoother under load, slightly more latency"
        : "Lowest latency, may stutter under load");

    // The legacy API can't test buffers before presenting them
    scanout.setEnabled(!m_settings.legacyAPI);
    scanoutRow.setSubtitle(m_settings.legacyAPI
        ? "Not available with the legacy DRM API"
        : "Fullscreen apps shown without compositing");

    apiNotice.setText(m_settings.legacyAPI
        ? "Only for drivers with problems with the atomic\nAPI. Direct scanout isn't available with it."
        : "");

    // The legacy API always moves the cursor with the legacy calls
    cursor.setEnabled(!m_settings.legacyAPI);
    cursorRow.setSubtitle(m_settings.legacyAPI
        ? "Always on with the legacy DRM API"
        : m_settings.legacyCursor
            ? "The cursor moves right away, apart from frames"
            : "The cursor moves with each frame (atomic commits)");

    // Logging out and back in is needed while the saved settings differ from the session's. If
    // Crystals didn't record them (a session started by an older version, which ignores the file),
    // it runs with the defaults.
    GraphicsSettings applied;

    if (!GraphicsSettings::LoadApplied(applied))
        applied = GraphicsSettings {};

    const bool needsRestart { !(applied == m_settings) };
    restartNotice.setText(needsRestart ? "Log out and back in to apply these changes." : "");
}
