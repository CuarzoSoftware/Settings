#include <Panes/AppearancePane.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/Core/Events/CZColorSchemeEvent.h>
#include <CZ/Marco/MApp.h>

using namespace CZ;
using Kind = AppearanceTile::Kind;

AppearancePane::Choice::Choice(Kind kind, const std::string &text, AKNode *parent) noexcept :
    column(YGFlexDirectionColumn, false, parent),
    tile(kind, &column),
    label(text, &column)
{
    column.layout().setAlignItems(YGAlignCenter);
    column.layout().setGap(YGGutterRow, 4.f);
    label.setFontSize(11.f);
}

AppearancePane::AppearancePane() noexcept : Pane("appearance", "Appearance")
{
    appearanceRow.layout().setPadding(YGEdgeVertical, 8.f);
    choices.layout().setGap(YGGutterColumn, 14.f);

    m_light = std::make_unique<Choice>(Kind::Light, "Light", &choices);
    m_dark = std::make_unique<Choice>(Kind::Dark, "Dark", &choices);
    m_auto = std::make_unique<Choice>(Kind::Auto, "Auto", &choices);

    for (auto *choice : { m_light.get(), m_dark.get(), m_auto.get() })
    {
        const Kind kind { choice == m_light.get() ? Kind::Light : choice == m_dark.get() ? Kind::Dark : Kind::Auto };
        choice->tile.onClick = [this, kind]{ choose(kind); };
    }

    schedule.onSelected.subscribe(this, [this](size_t i){
        m_settings.appearance = i == 1 ? Schedule::Kind::Custom : Schedule::Kind::Sunset;
        save();
        applyNow();
        refresh();
    });

    lightAt.onValueChanged.subscribe(this, [this](double){
        m_settings.lightAt = lightAt.minute();
        save();
        applyNow();
    });

    darkAt.onValueChanged.subscribe(this, [this](double){
        m_settings.darkAt = darkAt.minute();
        save();
        applyNow();
    });

    paneShown();
}

void AppearancePane::paneShown() noexcept
{
    m_settings = Schedule::Settings::Load();
    refresh();
}

void AppearancePane::colorSchemeEvent(const CZColorSchemeEvent &e)
{
    Pane::colorSchemeEvent(e);
    refresh();
}

void AppearancePane::choose(Kind kind) noexcept
{
    m_settings.automaticAppearance = kind == Kind::Auto;
    save();

    if (kind == Kind::Auto)
        applyNow();
    else
    {
        // Right away here, then system wide (the portal tells every app, this one too)
        if (auto app { MApp::Get() })
            app->setColorScheme(kind == Kind::Dark ? CZColorScheme::Dark : CZColorScheme::Light);

        Schedule::SetDarkMode(kind == Kind::Dark);
    }

    refresh();
}

void AppearancePane::applyNow() noexcept
{
    if (!m_settings.automaticAppearance)
        return;

    const bool dark { Schedule::At(time(nullptr), m_settings.appearance, m_settings.darkAt, m_settings.lightAt).on };

    if (auto app { MApp::Get() }; app && (app->colorScheme() == CZColorScheme::Dark) != dark)
        app->setColorScheme(dark ? CZColorScheme::Dark : CZColorScheme::Light);

    Schedule::SetDarkMode(dark);
}

void AppearancePane::save() noexcept
{
    m_settings.save();
}

void AppearancePane::refresh() noexcept
{
    const auto app { MApp::Get() };
    const bool dark { app && app->colorScheme() == CZColorScheme::Dark };
    const bool automatic { m_settings.automaticAppearance };

    m_light->tile.setSelected(!automatic && !dark);
    m_dark->tile.setSelected(!automatic && dark);
    m_auto->tile.setSelected(automatic);

    for (auto *choice : { m_light.get(), m_dark.get(), m_auto.get() })
        choice->label.setTextColor(choice->tile.selected() ? AKTheme::Label : AKTheme::SecondaryLabel);

    const bool custom { m_settings.appearance == Schedule::Kind::Custom };
    scheduleRow.setVisible(automatic);
    schedule.setSelectedIndex(custom ? 1 : 0);
    lightRow.setVisible(automatic && custom);
    darkRow.setVisible(automatic && custom);
    lightAt.setMinute(m_settings.lightAt);
    darkAt.setMinute(m_settings.darkAt);

    // When that is, today
    if (custom)
        scheduleRow.setSubtitle("");
    else if (const auto place { Schedule::TimeZonePlace() })
    {
        const auto sun { Schedule::Sun(time(nullptr), *place) };
        const auto minute = [](time_t t) {
            tm local {};
            localtime_r(&t, &local);
            return Schedule::Format(local.tm_hour * 60 + local.tm_min);
        };

        scheduleRow.setSubtitle("Light at sunrise (" + minute(sun.rise) + " today) and dark at sunset (" + minute(sun.set) + "), where your time zone is");
    }
    else
        scheduleRow.setSubtitle("Your time zone has no known place: light at 07:00 and dark at 19:00");
}
