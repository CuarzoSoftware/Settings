#include <Panes/NotificationsPane.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/AssetBroker/ABCore.h>
#include <CZ/AssetBroker/ABIconKey.h>
#include <CZ/Core/Events/CZColorSchemeEvent.h>
#include <CZ/XDG/XDGKit.h>
#include <CZ/XDG/XDGDesktopEntry.h>
#include <algorithm>

using namespace CZ;

static constexpr Int32 IconSize { 28 };

NotificationsPane::Row::Row(const std::string &id, const std::string &name, bool on, AKNode *parent) noexcept :
    id(id),
    row(name, parent),
    allowed(on, &row.trailing)
{
    icon.layout().setWidth(IconSize);
    icon.layout().setHeight(IconSize);
}

NotificationsPane::NotificationsPane() noexcept : Pane("notifications", "Notifications")
{
    m_xdgkit = XDGKit::Make();
    m_ab = ABCore::GetOrMake();

    // Do Not Disturb: Gazette's, kept in step with its notification center
    m_notifications = SVNotificationsClient::GetOrMake();
    m_notifications->onChanged.subscribe(this, [this]{ updateDnd(); });
    dndSwitch.onToggled.subscribe(this, [this](bool on){
        if (m_notifications->available() && m_notifications->doNotDisturb() != on)
            m_notifications->setDoNotDisturb(on);
    });
    updateDnd();

    note.setFontSize(11.f);
    note.setWraps(true);
    note.layout().setMargin(YGEdgeHorizontal, 10.f);
    note.layout().setMargin(YGEdgeTop, -14.f);
    note.setText("An app asks the first time it sends a notification. Notifications that don't say which app "
                 "they're from (a desktop-entry hint naming an installed app) are never shown.");

    load();
}

NotificationsPane::~NotificationsPane() noexcept = default;

void NotificationsPane::paneShown() noexcept
{
    load();
}

void NotificationsPane::colorSchemeEvent(const CZColorSchemeEvent &e)
{
    Pane::colorSchemeEvent(e);
    note.setTextColor(AKTheme::SecondaryLabel);
    dnd.subtitle.setTextColor(AKTheme::SecondaryLabel);

    for (auto &row : m_rows)
        row->row.subtitle.setTextColor(AKTheme::SecondaryLabel);
}

void NotificationsPane::load() noexcept
{
    m_apps = SVNotificationApps::Load();
    m_rows.clear();
    m_empty.reset();

    // By name, as shown
    struct Item { std::string id, name, icon; bool allowed; };
    std::vector<Item> items;

    for (const auto &app : m_apps.apps)
    {
        auto entry { m_xdgkit ? m_xdgkit->desktopEntry(app.id) : nullptr };
        items.push_back({ app.id, entry && !entry->name.empty() ? entry->name : app.id, entry ? entry->icon : std::string(), app.allowed });
    }

    std::sort(items.begin(), items.end(), [](const Item &a, const Item &b){
        const auto lower = [](std::string s) {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return char(std::tolower(c)); });
            return s;
        };
        return lower(a.name) < lower(b.name);
    });

    for (const auto &item : items)
    {
        auto &row { *m_rows.emplace_back(std::make_unique<Row>(item.id, item.name, item.allowed, &apps.card)) };

        if (m_ab)
        {
            ABIconKey key;
            key.size = IconSize;
            key.themes = { "WhiteSur-light", "WhiteSur", "" };
            key.appId = item.id;

            if (!item.icon.empty())
                key.names.push_back(item.icon);

            key.names.push_back(item.id);
            key.names.push_back("application-x-executable");
            row.icon.setImage(m_ab->icon(key, { IconSize * 2, IconSize * 2 }));
        }

        Row *r { &row };
        row.allowed.onToggled.subscribe(this, [this, r](bool on){
            m_apps.set(r->id, on);
            m_apps.save();
            update(*r);
        });

        update(row);
    }

    if (m_rows.empty())
    {
        m_empty = std::make_unique<AKFormRow>("No app has sent notifications yet", &apps.card);
        m_empty->title.setTextColor(AKTheme::SecondaryLabel);
    }

    note.setTextColor(AKTheme::SecondaryLabel);
}

void NotificationsPane::update(Row &row) noexcept
{
    row.row.setSubtitle(row.allowed.on() ? "Banners" : "Off");
    row.row.subtitle.setTextColor(AKTheme::SecondaryLabel);
}

void NotificationsPane::updateDnd() noexcept
{
    const bool available { m_notifications->available() };
    const bool on { available && m_notifications->doNotDisturb() };

    if (dndSwitch.on() != on)
        dndSwitch.setOn(on);

    dndSwitch.setEnabled(available);
    dnd.setSubtitle(!available ? "The notifications daemon (Gazette) isn't running" :
                    on ? "Notifications go to the notification center, without banners" :
                         "Notifications show banners");
    dnd.subtitle.setTextColor(AKTheme::SecondaryLabel);
}
