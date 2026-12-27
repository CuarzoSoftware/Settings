#include <Panes/TabletPane.h>
#include <CZ/AK/AKScene.h>
#include <CZ/Core/CZCore.h>
#include <CZ/Core/CZInputDevice.h>
#include <CZ/Core/CZTabletPadInfo.h>
#include <CZ/Core/CZTimer.h>
#include <CZ/Core/CZWeak.h>
#include <CZ/Marco/MApp.h>
#include <CZ/Marco/MScreen.h>
#include <CZ/Marco/Roles/MToplevel.h>
#include <algorithm>
#include <cmath>

using namespace CZ;
using Action = TabletSettings::Action;

/* ----------------------------------------- ButtonRow ------------------------------------------ */

TabletPane::ButtonRow::ButtonRow(const std::string &title, bool pen, AKNode *parent) noexcept :
    AKFormRow(title, parent),
    m_pen(pen)
{
    m_popup.onSelected.subscribe(this, [this](size_t i){
        if (i == m_askIndex)
            askKeys();
        else
            choose(m_choices[i]);
    });

    setAction({ pen ? Action::RightClick : Action::App, {} });
}

void TabletPane::ButtonRow::setAction(const Action &action) noexcept
{
    m_action = action;
    m_choices.clear();
    std::vector<std::string> items;

    const auto add = [&](const std::string &text, Action choice) {
        items.emplace_back(text);
        m_choices.emplace_back(std::move(choice));
    };

    if (m_pen)
    {
        add("Right Click", { Action::RightClick, {} });
        add("Middle Click", { Action::MiddleClick, {} });
    }
    else
        add("Set by the App", { Action::App, {} });

    const size_t keys { items.size() };

    if (action.type == Action::Keys && !action.keys.empty())
        add(KeystrokeDialog::Text(action.keys), action);

    m_askIndex = items.size();
    add("Keystroke…", {});

    const size_t desktop { items.size() };
    add("Exposé", { Action::Expose, {} });
    add("Show Desktop", { Action::ShowDesktop, {} });
    add("Launchpad", { Action::Launchpad, {} });

    const size_t none { items.size() };
    add("Do Nothing", { Action::None, {} });

    size_t selected { none };

    for (size_t i = 0; i < m_choices.size(); i++)
        if (i != m_askIndex && m_choices[i] == action)
            selected = i;

    m_popup.setItems(items, selected);
    m_popup.startGroup(keys);
    m_popup.startGroup(desktop);
    m_popup.startGroup(none);
}

void TabletPane::ButtonRow::choose(Action action) noexcept
{
    setAction(action);

    if (onChanged)
        onChanged(m_action);
}

void TabletPane::ButtonRow::askKeys() noexcept
{
    // Not changed until the keys are saved
    setAction(Action(m_action));

    auto *window { scene() ? dynamic_cast<MToplevel*>(scene()->window()) : nullptr };

    if (!window)
        return;

    m_dialog = std::make_unique<KeystrokeDialog>([this](const std::vector<UInt32> &keys){ choose({ Action::Keys, keys }); });
    m_dialog->open(*window);
}

/* ----------------------------------------- TabletPane ----------------------------------------- */

TabletPane::TabletPane() noexcept : Pane("tablet", "Tablet")
{
    display.onSelected.subscribe(this, [this](size_t i){ m_settings.display = m_displays[i]; m_settings.save(); });

    proportionsRow.setSubtitle("Uses only the part of the tablet with the shape of the screen");
    proportions.onToggled.subscribe(this, [this](bool on){ m_settings.keepProportions = on; m_settings.save(); });

    feelRow.setSubtitle("How firmly to press");
    feel.onStepChanged = [this](UInt32 step){
        m_settings.tipFeel = -1. + 2. * double(step) / double(FeelSteps - 1);
        m_settings.save();
    };

    lower.onChanged = [this](const Action &action){ m_settings.lowerButton = action; m_settings.save(); };
    upper.onChanged = [this](const Action &action){ m_settings.upperButton = action; m_settings.save(); };

    auto app { MApp::Get() };
    app->onTabletDevicesChanged.subscribe(this, [this]{ updateDevices(); });
    app->onScreenPlugged.subscribe(this, [this](MScreen &){ updateDisplays(); });
    app->onScreenUnplugged.subscribe(this, [this](MScreen &){
        // It's still among the screens until this returns
        CZTimer::OneShot(0, [ref { CZWeak<TabletPane>(this) }](CZTimer*){ if (ref) ref->updateDisplays(); });
    });
    CZCore::Get()->onKeymapChanged.subscribe(this, [this]{ updateButtons(); }); // The names of the keys

    load();
    feel.updateColors();
}

void TabletPane::paneShown() noexcept
{
    load();
}

void TabletPane::load() noexcept
{
    m_settings = TabletSettings::Load();
    proportions.setOn(m_settings.keepProportions, false);

    const double step { std::round((m_settings.tipFeel + 1.) * 0.5 * double(FeelSteps - 1)) };
    feel.setStep(UInt32(std::clamp(step, 0., double(FeelSteps - 1))));
    updateDisplays();
    updateDevices();
}

void TabletPane::updateDevices() noexcept
{
    std::string name;
    size_t count { 0 }, tablets { 0 };

    for (const auto &device : MApp::Get()->tabletDevices())
    {
        if (device->caps.has(CZInputDevice::TabletTool))
        {
            tablets++;

            if (name.empty())
                name = device->name;
        }

        if (device->padInfo)
            count = std::max<size_t>(count, device->padInfo->buttonCount);
    }

    // "Wacom Intuos S Pen" is only its part for the pen
    if (name.ends_with(" Pen"))
        name.resize(name.size() - 4);

    const bool any { tablets > 0 };
    statusRow.title.setText(!any ? "No tablet connected" : name.empty() ? "Graphics tablet" : name);
    statusRow.setSubtitle(!any ? "Connect a graphics tablet to change its settings." :
                          tablets > 1 ? "Connected, with " + std::to_string(tablets - 1) + " more. They all share these settings." : "Connected");
    mapping.setVisible(any);
    pen.setVisible(any);
    buttons.setVisible(any && count > 0);

    if (buttonRows.size() != count)
    {
        buttonRows.clear();

        for (UInt32 i = 0; i < count; i++)
        {
            auto &row { buttonRows.emplace_back(std::make_unique<ButtonRow>("Button " + std::to_string(i + 1), false, &buttons.card)) };
            row->onChanged = [this, i](const Action &action){ m_settings.padButtons[i] = action; m_settings.save(); };
        }
    }

    updateButtons();
}

void TabletPane::updateButtons() noexcept
{
    lower.setAction(m_settings.lowerButton);
    upper.setAction(m_settings.upperButton);

    for (UInt32 i = 0; i < buttonRows.size(); i++)
    {
        const auto it { m_settings.padButtons.find(i) };
        buttonRows[i]->setAction(it == m_settings.padButtons.end() ? Action() : it->second);
    }
}

void TabletPane::updateDisplays() noexcept
{
    std::vector<std::string> items { "Where the Pointer Is" };
    m_displays = { "" };

    for (const MScreen *screen : MApp::Get()->screens())
    {
        const auto &props { screen->props() };

        if (props.name.empty())
            continue;

        items.emplace_back(props.model.empty() ? props.name : props.model + " (" + props.name + ")");
        m_displays.emplace_back(props.name);
    }

    auto selected { std::find(m_displays.begin(), m_displays.end(), m_settings.display) };
    const bool connected { selected != m_displays.end() };

    if (!connected)
    {
        items.emplace_back(m_settings.display + " (Not Connected)");
        selected = m_displays.insert(m_displays.end(), m_settings.display);
    }

    const size_t index { size_t(selected - m_displays.begin()) };
    display.setItems(items, index);
    display.startGroup(1);
}
