#include <Panes/DesktopPane.h>

using namespace CZ;

DesktopPane::DesktopPane() noexcept : Pane("desktop", "Desktop & Dock")
{
    edge.onToggled.subscribe(this, [this](bool on){ m_settings.edgeTiling = on; save(); });
    menuBar.onToggled.subscribe(this, [this](bool on){ m_settings.menuBarFill = on; save(); });
    alt.onToggled.subscribe(this, [this](bool on){ m_settings.altTiling = on; save(); });
    margins.onToggled.subscribe(this, [this](bool on){ m_settings.margins = on; save(); });

    tabsRow.setSubtitle("Drop a window on another\u2019s title bar to group them as tabs");
    tabsSwitch.onToggled.subscribe(this, [this](bool on){ m_settings.tabs = on; save(); });

    load();
}

void DesktopPane::paneShown() noexcept
{
    load();
}

void DesktopPane::load() noexcept
{
    m_settings = WindowSettings::Load();
    edge.setOn(m_settings.edgeTiling, false);
    menuBar.setOn(m_settings.menuBarFill, false);
    alt.setOn(m_settings.altTiling, false);
    margins.setOn(m_settings.margins, false);
    tabsSwitch.setOn(m_settings.tabs, false);

    // Margins only matter while some way of tiling is on
    margins.setEnabled(m_settings.edgeTiling || m_settings.menuBarFill || m_settings.altTiling);
}

void DesktopPane::save() noexcept
{
    m_settings.save();
    margins.setEnabled(m_settings.edgeTiling || m_settings.menuBarFill || m_settings.altTiling);
}
