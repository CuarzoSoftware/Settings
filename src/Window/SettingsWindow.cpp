#include <Window/SettingsWindow.h>
#include <Panes/WiFiPane.h>
#include <Panes/DisplaysPane.h>
#include <Panes/SoundPane.h>
#include <Panes/KeyboardPane.h>
#include <Panes/TabletPane.h>
#include <Panes/TrackpadPane.h>
#include <Panes/MousePane.h>
#include <Panes/AccessibilityPane.h>
#include <Panes/LockScreenPane.h>
#include <Panes/AccountsPane.h>
#include <Panes/WallpaperPane.h>
#include <Panes/AppearancePane.h>
#include <Panes/NotificationsPane.h>
#include <Panes/UserPane.h>
#include <Panes/DesktopPane.h>
#include <Panes/GeneralPane.h>
#include <Panes/PlaceholderPane.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/Core/CZTimer.h>
#include <CZ/Core/CZKeymap.h>
#include <CZ/Core/Events/CZKeyboardKeyEvent.h>
#include <CZ/AK/Nodes/AKCoreTextEditor.h>
#include <linux/input-event-codes.h>
#include <cstdio>

using namespace CZ;

SettingsWindow::SettingsWindow() noexcept
{
    setTitle("System Settings");
    setColor(CZAdaptiveColor(0)); // Transparent: the sidebar shows the background blur
    layout().setFlexDirection(YGFlexDirectionRow);
    sidebar.setWidth(SidebarWidth);
    layout().setWidth(DefaultWidth);
    layout().setHeight(DefaultHeight);
    setMinSize(SkISize::Make(Int32(sidebar.minWidth()) + MinPaneWidth, MinHeight));

    sidebar.list.onSelectionChanged.subscribe(this, [this](AKSidebarItem *item){
        if (item)
            present(item->id);
    });

    // The user at the top of the sidebar: their account
    sidebar.user.onClick.subscribe(this, [this](const auto &){ show("user"); });

    paneArea.back.onClick.subscribe(this, [this](const auto &){ goBack(); });
    paneArea.forward.onClick.subscribe(this, [this](const auto &){ goForward(); });

    show("wifi");
}

SettingsWindow::PaneArea::PaneArea(AKNode *parent) noexcept : AKSolidColor(AKTheme::WindowBackground, parent)
{
    layout().setFlex(1.f);
    layout().setMinWidth(MinPaneWidth);
    layout().setHeightPercent(100.f);
    enableChildrenClipping(false); // The separator is drawn just outside its left edge

    toolbar.userCaps.add(UCWindowMove);
    toolbar.layout().setHeight(MSidebar::HeaderHeight);
    toolbar.layout().setFlexShrink(0.f);
    toolbar.layout().setAlignItems(YGAlignCenter);
    toolbar.layout().setPadding(YGEdgeHorizontal, 12.f);
    toolbar.layout().setGap(YGGutterColumn, 4.f);

    title.setFontSize(15.f);
    title.setFontStyle(SkFontStyle(SkFontStyle::kBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant));
    title.setTextColor(AKTheme::Label);
    title.layout().setMargin(YGEdgeLeft, 8.f);
    title.setPassive();

    scroll.layout().setFlex(1.f);
    scroll.slot()->layout().setPadding(YGEdgeHorizontal, PanePadding);
    scroll.slot()->layout().setPadding(YGEdgeBottom, PanePadding);
    scroll.slot()->layout().setPadding(YGEdgeTop, 6.f);

    separator.enableDiminishOpacityOnInactive(true);

    toolbarShadow.setHeaderSize(MSidebar::HeaderHeight);
    toolbarShadow.setStrength(0.6f);
    toolbarShadow.showWhileScrolled(&scroll);
}

Pane *SettingsWindow::pane(const std::string &id) noexcept
{
    if (auto it { m_panes.find(id) }; it != m_panes.end())
        return it->second.get();

    std::unique_ptr<Pane> pane;

    if (id == "wifi")
        pane = std::make_unique<WiFiPane>();
    else if (id == "displays")
        pane = std::make_unique<DisplaysPane>();
    else if (id == "sound")
        pane = std::make_unique<SoundPane>();
    else if (id == "keyboard")
        pane = std::make_unique<KeyboardPane>();
    else if (id == "mouse")
        pane = std::make_unique<MousePane>();
    else if (id == "tablet")
        pane = std::make_unique<TabletPane>();
    else if (id == "trackpad")
        pane = std::make_unique<TrackpadPane>();
    else if (id == "accessibility")
        pane = std::make_unique<AccessibilityPane>();
    else if (id == "lockscreen")
        pane = std::make_unique<LockScreenPane>();
    else if (id == "accounts")
        pane = std::make_unique<AccountsPane>();
    else if (id == "notifications")
        pane = std::make_unique<NotificationsPane>();
    else if (id == "appearance")
        pane = std::make_unique<AppearancePane>();
    else if (id == "desktop")
        pane = std::make_unique<DesktopPane>();
    else if (id == "general")
        pane = std::make_unique<GeneralPane>();
    else if (id == "wallpaper")
        pane = std::make_unique<WallpaperPane>();
    else if (id == "user")
    {
        auto user { std::make_unique<UserPane>() };
        user->onChanged.subscribe(this, [this]{ sidebar.user.refresh(); });
        pane = std::move(user);
    }
    else if (AKSidebarItem *item { sidebar.list.item(id) })
        pane = std::make_unique<PlaceholderPane>(id, item->label.text(), item->tile.icon.icon(), item->tileColor());
    else
        return nullptr;

    return (m_panes[id] = std::move(pane)).get();
}

void SettingsWindow::show(const std::string &id) noexcept
{
    // Not a section: no section stays selected
    if (id == "user")
    {
        sidebar.list.setSelectedItem(nullptr);
        present(id);
        return;
    }

    // Selecting it presents it (see the constructor)
    if (AKSidebarItem *item { sidebar.list.item(id) })
    {
        if (sidebar.list.selectedItem() == item)
            present(id);
        else
            sidebar.list.setSelectedItem(item);
    }
}

void SettingsWindow::present(const std::string &id) noexcept
{
    Pane *next { pane(id) };

    if (!next || next == m_current)
        return;

    if (m_current)
    {
        if (!m_navigating)
        {
            m_backStack.push_back(m_current->id);
            m_forwardStack.clear();
        }

        m_current->paneHidden();
        m_current->setParent(nullptr);
    }

    m_current = next;
    sidebar.user.setSelected(id == "user");
    m_current->setParent(&paneArea.scroll);
    paneArea.scroll.setOffset(0.f, 0.f);
    paneArea.title.setText(m_current->title);
    m_current->paneShown();
    updateNavigation();
}

void SettingsWindow::goBack() noexcept
{
    if (m_backStack.empty() || !m_current)
        return;

    const std::string id { m_backStack.back() };
    m_backStack.pop_back();
    m_forwardStack.push_back(m_current->id);
    m_navigating = true;
    show(id);
    m_navigating = false;
    updateNavigation();
}

void SettingsWindow::goForward() noexcept
{
    if (m_forwardStack.empty() || !m_current)
        return;

    const std::string id { m_forwardStack.back() };
    m_forwardStack.pop_back();
    m_backStack.push_back(m_current->id);
    m_navigating = true;
    show(id);
    m_navigating = false;
    updateNavigation();
}

void SettingsWindow::updateNavigation() noexcept
{
    paneArea.back.setEnabled(!m_backStack.empty());
    paneArea.forward.setEnabled(!m_forwardStack.empty());
}

void SettingsWindow::keyboardKeyEvent(const CZKeyboardKeyEvent &e)
{
    MToplevel::keyboardKeyEvent(e);

    // Tab, Shift+Tab: the pane's next or previous field
    if (e.isPressed && e.code == KEY_TAB && !CZKeymap::CtrlHeld() && !CZKeymap::AltHeld())
        AKCoreTextEditor::FocusNext(&paneArea, CZKeymap::ShiftHeld());
}
