#ifndef NOTIFICATIONSPANE_H
#define NOTIFICATIONSPANE_H

#include <Panes/Pane.h>
#include <CZ/Services/SVNotificationApps.h>
#include <CZ/Services/SVNotificationsClient.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKFormRow.h>
#include <CZ/AK/Nodes/AKImage.h>
#include <CZ/AK/Nodes/AKSwitch.h>
#include <CZ/AK/Nodes/AKText.h>
#include <memory>
#include <vector>

namespace CZ { class XDGKit; class ABCore; }

/**
 * @brief Notifications: Do Not Disturb (the same switch as the notification center's) and each
 *        app's notifications on or off, like macOS's Application Notifications.
 *
 * Apps are listed once they sent one (the notifications daemon asked whether to allow them), see
 * CZ::SVNotificationApps.
 */
class NotificationsPane final : public Pane
{
public:
    NotificationsPane() noexcept;
    ~NotificationsPane() noexcept;

    CZ::AKFormSection general { "", this };
    CZ::AKFormRow dnd { "Do Not Disturb", &general.card };
    CZ::AKSwitch dndSwitch { false, &dnd.trailing };

    CZ::AKFormSection apps { "Application Notifications", this };
    CZ::AKText note { "", this };

    /// Read again: apps may have been asked about meanwhile.
    void paneShown() noexcept override;

protected:
    void colorSchemeEvent(const CZ::CZColorSchemeEvent &e) override;

private:
    struct Row
    {
        Row(const std::string &id, const std::string &name, bool allowed, CZ::AKNode *parent) noexcept;
        std::string id;
        CZ::AKFormRow row;
        CZ::AKImage icon { &row.leading };
        CZ::AKSwitch allowed;
    };

    void load() noexcept;
    void update(Row &row) noexcept;
    void updateDnd() noexcept;

    CZ::SVNotificationApps m_apps;
    std::shared_ptr<CZ::SVNotificationsClient> m_notifications; // Gazette's Do Not Disturb
    std::shared_ptr<CZ::XDGKit> m_xdgkit;
    std::shared_ptr<CZ::ABCore> m_ab;
    std::vector<std::unique_ptr<Row>> m_rows;
    std::unique_ptr<CZ::AKFormRow> m_empty;
};

#endif // NOTIFICATIONSPANE_H
