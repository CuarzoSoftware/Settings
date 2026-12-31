#include <Panes/AccessibilityPane.h>

using namespace CZ;

AccessibilityPane::AccessibilityPane() noexcept : Pane("accessibility", "Accessibility")
{
    reduceTransparencyRow.setSubtitle("Menus, bars and sidebars are opaque instead of blurring what's behind them");
    reduceTransparency.onToggled.subscribe(this, [this](bool on){
        m_settings.reduceTransparency = on;
        m_settings.save();
    });

    scrollZoomRow.setSubtitle("Scroll up or down while holding the modifier key to zoom in or out");
    scrollZoom.onToggled.subscribe(this, [this](bool on){
        m_settings.scrollZoom = on;
        m_settings.save();
        modifier.setEnabled(on);
    });

    // Same order as AccessibilitySettings::Modifier
    modifier.onSelected.subscribe(this, [this](size_t i){
        m_settings.zoomModifier = i == 1 ? AccessibilitySettings::Modifier::Alt :
                                  i == 2 ? AccessibilitySettings::Modifier::Super :
                                           AccessibilitySettings::Modifier::Control;
        m_settings.save();
    });

    onlyNewDamageRow.setSubtitle("Clears the screen to black in each frame and draws only what changed");
    onlyNewDamage.onToggled.subscribe(this, [this](bool on){
        m_settings.onlyNewDamage = on;
        m_settings.save();
    });

    debugShortcutsRow.setSubtitle("Ctrl+Shift+Esc quits Crystals without asking, Ctrl+Shift+T rotates the screen, "
                                  "Super+M changes its resolution and F1 opens foot");
    debugShortcuts.onToggled.subscribe(this, [this](bool on){
        m_settings.debugShortcuts = on;
        m_settings.save();
    });

    load();
}

void AccessibilityPane::paneShown() noexcept
{
    load();
}

void AccessibilityPane::load() noexcept
{
    m_settings = AccessibilitySettings::Load();
    reduceTransparency.setOn(m_settings.reduceTransparency, false);
    onlyNewDamage.setOn(m_settings.onlyNewDamage, false);
    debugShortcuts.setOn(m_settings.debugShortcuts, false);
    scrollZoom.setOn(m_settings.scrollZoom, false);
    modifier.setSelectedIndex(size_t(m_settings.zoomModifier));
    modifier.setEnabled(m_settings.scrollZoom);
}
