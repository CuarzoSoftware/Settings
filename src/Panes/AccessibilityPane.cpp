#include <Panes/AccessibilityPane.h>

using namespace CZ;

AccessibilityPane::AccessibilityPane() noexcept : Pane("accessibility", "Accessibility")
{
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

    load();
}

void AccessibilityPane::paneShown() noexcept
{
    load();
}

void AccessibilityPane::load() noexcept
{
    m_settings = AccessibilitySettings::Load();
    scrollZoom.setChecked(m_settings.scrollZoom);
    modifier.setSelectedIndex(size_t(m_settings.zoomModifier));
    modifier.setEnabled(m_settings.scrollZoom);
}
