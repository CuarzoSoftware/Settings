#ifndef KEYSTROKEDIALOG_H
#define KEYSTROKEDIALOG_H

#include <CZ/Marco/Roles/MDialog.h>
#include <CZ/AK/Nodes/AKText.h>
#include <functional>
#include <string>
#include <vector>

/**
 * @brief Asks for some keys, e.g. for a button that presses them: the user presses them and saves.
 *
 * Modifiers with or without another key. Every key counts, also Return and Escape: the buttons are clicked.
 * It doesn't get the shortcuts of the desktop (e.g. Super+D).
 */
class KeystrokeDialog final : public CZ::MDialog
{
public:
    /// @param onSaved Called with the evdev codes of the keys, the modifiers first.
    KeystrokeDialog(std::function<void(const std::vector<CZ::UInt32> &)> onSaved) noexcept;

    /// As in menus, e.g. "⌃Z", with the current keyboard layout.
    static std::string Text(const std::vector<CZ::UInt32> &keys) noexcept;

protected:
    void keyboardKeyEvent(const CZ::CZKeyboardKeyEvent &e) override;

private:
    CZ::AKText m_text { "", &content };
    CZ::AKButton *m_save;
    std::vector<CZ::UInt32> m_keys;
};

#endif // KEYSTROKEDIALOG_H
