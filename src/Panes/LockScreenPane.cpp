#include <Panes/LockScreenPane.h>
#include <algorithm>

using namespace CZ;

LockScreenPane::LockScreenPane() noexcept : Pane("lockscreen", "Lock Screen")
{
    requirePasswordRow.setSubtitle("Waking it up after sleeping at least this long asks for your password. "
                                   "Immediately: the screens go black before it sleeps");
    requirePassword.onSelected.subscribe(this, [this](size_t i){
        if (i >= Delays.size())
            return;

        m_settings.requirePasswordAfter = Delays[i];
        m_settings.save();
    });

    load();
}

void LockScreenPane::paneShown() noexcept
{
    load();
}

void LockScreenPane::load() noexcept
{
    m_settings = LockScreenSettings::Load();

    // A value set by hand: the closest choice at or after it
    size_t index { Delays.size() - 1 };

    if (m_settings.requirePasswordAfter != LockScreenSettings::Never)
        for (size_t i = 0; i + 1 < Delays.size(); i++)
            if (Delays[i] >= m_settings.requirePasswordAfter)
            {
                index = i;
                break;
            }

    requirePassword.setSelectedIndex(index);
}
