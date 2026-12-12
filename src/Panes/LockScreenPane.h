#ifndef LOCKSCREENPANE_H
#define LOCKSCREENPANE_H

#include <Panes/Pane.h>
#include <Backend/LockScreen.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKFormRow.h>
#include <CZ/Marco/Nodes/MPopUpButton.h>
#include <array>

/**
 * @brief Lock Screen: when waking the computer from sleep asks for the password (like macOS's
 *        "Require password after screen saver begins or display is turned off").
 *
 * Saved to LockScreenSettings (read by Crystals each time the computer sleeps and wakes up).
 */
class LockScreenPane final : public Pane
{
public:
    LockScreenPane() noexcept;

    /// The choices, in seconds (LockScreenSettings::Never last), as macOS's.
    static constexpr std::array<int, 9> Delays { 0, 5, 60, 5 * 60, 15 * 60, 60 * 60, 4 * 60 * 60, 8 * 60 * 60, LockScreenSettings::Never };

    CZ::AKFormSection sleep { "", this };
    CZ::AKFormRow requirePasswordRow { "Require password after the computer sleeps", &sleep.card };
    CZ::MPopUpButton requirePassword { { "Immediately", "After 5 seconds", "After 1 minute", "After 5 minutes",
                                         "After 15 minutes", "After 1 hour", "After 4 hours", "After 8 hours", "Never" },
                                       &requirePasswordRow.trailing };

    /// Read again: the file may have been edited meanwhile.
    void paneShown() noexcept override;

private:
    void load() noexcept;
    LockScreenSettings m_settings;
};

#endif // LOCKSCREENPANE_H
