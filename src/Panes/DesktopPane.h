#ifndef DESKTOPPANE_H
#define DESKTOPPANE_H

#include <Panes/Pane.h>
#include <Backend/Windows.h>
#include <Nodes/WindowsPicture.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKFormRow.h>
#include <CZ/AK/Nodes/AKSwitch.h>

/**
 * @brief Desktop & Dock: window snapping and tabs, in three groups (Snapping, Tiled windows, Tabs),
 *        each with a picture of what it does.
 *
 * Saved to WindowSettings: Crystals applies them right away.
 */
class DesktopPane final : public Pane
{
public:
    DesktopPane() noexcept;

    CZ::AKFormSection snapping { "Snapping", this };
    WindowsPicture snappingPicture { WindowsPicture::Snapping, &snapping.card };
    CZ::AKFormRow edgeRow { "Drag windows to screen edges to tile", &snapping.card };
    CZ::AKSwitch edge { true, &edgeRow.trailing };
    CZ::AKFormRow menuBarRow { "Drag windows to menu bar to fill screen", &snapping.card };
    CZ::AKSwitch menuBar { true, &menuBarRow.trailing };
    CZ::AKFormRow altRow { "Hold Alt key while dragging windows to tile", &snapping.card };
    CZ::AKSwitch alt { true, &altRow.trailing };

    CZ::AKFormSection tiled { "Tiled windows", this };
    WindowsPicture tiledPicture { WindowsPicture::Margins, &tiled.card };
    CZ::AKFormRow marginsRow { "Tiled windows have margins", &tiled.card };
    CZ::AKSwitch margins { false, &marginsRow.trailing };

    CZ::AKFormSection tabs { "Tabs", this };
    WindowsPicture tabsPicture { WindowsPicture::Tabs, &tabs.card };
    CZ::AKFormRow tabsRow { "Window tabs", &tabs.card };
    CZ::AKSwitch tabsSwitch { true, &tabsRow.trailing };

    /// Read again: the file may have been edited meanwhile.
    void paneShown() noexcept override;

private:
    void load() noexcept;
    void save() noexcept;
    WindowSettings m_settings;
};

#endif // DESKTOPPANE_H
