#ifndef ACCESSIBILITYPANE_H
#define ACCESSIBILITYPANE_H

#include <Panes/Pane.h>
#include <Backend/Accessibility.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKFormRow.h>
#include <CZ/AK/Nodes/AKSwitch.h>
#include <CZ/Marco/Nodes/MPopUpButton.h>

/**
 * @brief Accessibility: display (reduce transparency: no background blur in apps), zoom
 *        (scrolling while holding a modifier key zooms the screen) and debugging (only what
 *        changes in each frame is rendered, the shortcuts for development).
 *
 * Saved to AccessibilitySettings (applied by Crystals right away).
 */
class AccessibilityPane final : public Pane
{
public:
    AccessibilityPane() noexcept;

    CZ::AKFormSection display { "Display", this };
    CZ::AKFormRow reduceTransparencyRow { "Reduce transparency", &display.card };
    CZ::AKSwitch reduceTransparency { false, &reduceTransparencyRow.trailing };

    CZ::AKFormSection zoom { "Zoom", this };
    CZ::AKFormRow scrollZoomRow { "Use scroll gesture with modifier keys to zoom", &zoom.card };
    CZ::AKSwitch scrollZoom { false, &scrollZoomRow.trailing };
    CZ::AKFormRow modifierRow { "Modifier key for scroll gesture", &zoom.card };
    CZ::MPopUpButton modifier { { "Control", "Alt", "Super" }, &modifierRow.trailing };

    CZ::AKFormSection debugging { "Debugging", this };
    CZ::AKFormRow onlyNewDamageRow { "Only render new damage", &debugging.card };
    CZ::AKSwitch onlyNewDamage { false, &onlyNewDamageRow.trailing };
    CZ::AKFormRow debugShortcutsRow { "Debug shortcuts", &debugging.card };
    CZ::AKSwitch debugShortcuts { true, &debugShortcutsRow.trailing };

    /// Read again: the file may have been edited meanwhile.
    void paneShown() noexcept override;

private:
    void load() noexcept;
    AccessibilitySettings m_settings;
};

#endif // ACCESSIBILITYPANE_H
