#ifndef APPEARANCEPANE_H
#define APPEARANCEPANE_H

#include <Panes/Pane.h>
#include <Nodes/AppearanceTile.h>
#include <Nodes/TimeField.h>
#include <Shared/Schedule.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKFormRow.h>
#include <CZ/AK/Nodes/AKText.h>
#include <CZ/Marco/Nodes/MPopUpButton.h>

/**
 * @brief Appearance: Light, Dark or Auto, like macOS's.
 *
 * Auto is dark from sunset to sunrise (of the time zone's place), or from one time of the day to
 * another: Settings' schedule task switches it then (see Schedule).
 */
class AppearancePane final : public Pane
{
public:
    AppearancePane() noexcept;

    CZ::AKFormSection section { "", this };
    CZ::AKFormRow appearanceRow { "Appearance", &section.card };
    CZ::AKContainer choices { YGFlexDirectionRow, false, &appearanceRow.trailing };

    CZ::AKFormRow scheduleRow { "Schedule", &section.card };
    CZ::MPopUpButton schedule { { "Sunset to Sunrise", "Custom" }, &scheduleRow.trailing };
    CZ::AKFormRow lightRow { "Light", &section.card };
    TimeField lightAt { &lightRow.trailing };
    CZ::AKFormRow darkRow { "Dark", &section.card };
    TimeField darkAt { &darkRow.trailing };

    /// Read again: the schedule or the appearance may have changed meanwhile.
    void paneShown() noexcept override;

protected:
    void colorSchemeEvent(const CZ::CZColorSchemeEvent &e) override;

private:
    struct Choice
    {
        Choice(AppearanceTile::Kind kind, const std::string &label, CZ::AKNode *parent) noexcept;
        CZ::AKContainer column;
        AppearanceTile tile;
        CZ::AKText label;
    };

    void choose(AppearanceTile::Kind kind) noexcept;
    void applyNow() noexcept; // Auto: as the schedule says
    void save() noexcept;
    void refresh() noexcept;

    Schedule::Settings m_settings;
    std::unique_ptr<Choice> m_light, m_dark, m_auto;
};

#endif // APPEARANCEPANE_H
