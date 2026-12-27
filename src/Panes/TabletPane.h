#ifndef TABLETPANE_H
#define TABLETPANE_H

#include <Panes/Pane.h>
#include <Backend/Tablet.h>
#include <Nodes/KeystrokeDialog.h>
#include <Nodes/SteppedSlider.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKFormRow.h>
#include <CZ/AK/Nodes/AKSwitch.h>
#include <CZ/Marco/Nodes/MPopUpButton.h>
#include <functional>
#include <memory>
#include <vector>

/**
 * @brief Tablet: the screen graphics tablets cover, how firmly pens have to be pressed, and what the
 *        buttons of the pen and the tablet do.
 *
 * Saved to TabletSettings (applied by Crystals right away). Without a tablet it only says so.
 */
class TabletPane final : public Pane
{
public:
    TabletPane() noexcept;

    static constexpr CZ::UInt32 FeelSteps { 7 }; // Soft (-1) … Firm (1), the middle one is 0

    /// A button and the list of what it can do.
    class ButtonRow final : public CZ::AKFormRow
    {
    public:
        /// @param pen Of the pen: can click instead of being left to the app.
        ButtonRow(const std::string &title, bool pen, CZ::AKNode *parent) noexcept;

        void setAction(const TabletSettings::Action &action) noexcept;

        /// The user chose another one.
        std::function<void(const TabletSettings::Action &)> onChanged;

    private:
        void choose(TabletSettings::Action action) noexcept;
        void askKeys() noexcept;
        const bool m_pen;
        TabletSettings::Action m_action;
        std::vector<TabletSettings::Action> m_choices; // Of each item but "Keystroke…"
        size_t m_askIndex { 0 };                       // "Keystroke…"
        CZ::MPopUpButton m_popup { {}, &trailing };
        std::unique_ptr<KeystrokeDialog> m_dialog;
    };

    CZ::AKFormSection status { "", this };
    CZ::AKFormRow statusRow { "", &status.card };

    CZ::AKFormSection mapping { "Mapping", this };
    CZ::AKFormRow displayRow { "Display", &mapping.card };
    CZ::MPopUpButton display { {}, &displayRow.trailing };
    CZ::AKFormRow proportionsRow { "Keep proportions", &mapping.card };
    CZ::AKSwitch proportions { false, &proportionsRow.trailing };

    CZ::AKFormSection pen { "Pen", this };
    CZ::AKFormRow feelRow { "Tip feel", &pen.card };
    SteppedSlider feel { "Soft", "Firm", FeelSteps, &feelRow.trailing };
    ButtonRow lower { "Lower button", true, &pen.card };
    ButtonRow upper { "Upper button", true, &pen.card };

    CZ::AKFormSection buttons { "Tablet Buttons", this };
    std::vector<std::unique_ptr<ButtonRow>> buttonRows;

    /// Read again: the file may have been edited meanwhile.
    void paneShown() noexcept override;

private:
    void load() noexcept;
    void updateDevices() noexcept;
    void updateDisplays() noexcept;
    void updateButtons() noexcept;
    TabletSettings m_settings;
    std::vector<std::string> m_displays; // The name of each item's output
};

#endif // TABLETPANE_H
