#include <Nodes/KeystrokeDialog.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/Core/CZCore.h>
#include <CZ/Core/CZKeymap.h>
#include <CZ/Core/Events/CZKeyboardKeyEvent.h>
#include <CZ/Heaven/HNShortcut.h>
#include <linux/input-event-codes.h>
#include <algorithm>
#include <utility>

using namespace CZ;

// In the order of menus
static constexpr std::pair<UInt32, const char*> Modifiers[]
{
    { KEY_LEFTCTRL, "⌃" },
    { KEY_LEFTALT, "⌥" },
    { KEY_LEFTSHIFT, "⇧" },
    { KEY_LEFTMETA, "⌘" }
};

// The left one of each pair
static UInt32 Canonical(UInt32 code) noexcept
{
    switch (code)
    {
    case KEY_RIGHTCTRL:  return KEY_LEFTCTRL;
    case KEY_RIGHTSHIFT: return KEY_LEFTSHIFT;
    case KEY_RIGHTMETA:  return KEY_LEFTMETA;
    default:             return code; // The right Alt is AltGr in many layouts
    }
}

std::string KeystrokeDialog::Text(const std::vector<UInt32> &keys) noexcept
{
    std::string text;

    for (UInt32 code : keys)
    {
        const auto modifier { std::find_if(std::begin(Modifiers), std::end(Modifiers), [code](const auto &m) { return m.first == code; }) };

        if (modifier != std::end(Modifiers))
            text += modifier->second;
        else if (code == KEY_RIGHTALT)
            text += "AltGr";
        else
        {
            const auto keymap { CZCore::Get()->keymap() };
            const std::string label { HNShortcut(0, keymap ? keymap->baseKeysym(code) : 0).keyLabel() };
            text += label.empty() ? "Key " + std::to_string(code) : label;
        }
    }

    return text;
}

KeystrokeDialog::KeystrokeDialog(std::function<void(const std::vector<UInt32> &)> onSaved) noexcept :
    MDialog("Keystroke", "Press the keys you want the button to type.")
{
    m_text.setFontSize(24.f);
    m_text.layout().setAlignSelf(YGAlignCenter);
    m_text.layout().setMargin(YGEdgeVertical, 10.f);
    m_text.setText("–");
    m_text.setTextColor(AKTheme::TertiaryLabel);

    addButton("Cancel", Role::Cancel);
    m_save = &addButton("Save", Role::Default, [this, onSaved = std::move(onSaved)]{
        onSaved(m_keys);
        return true;
    });
    m_save->setEnabled(false);
}

void KeystrokeDialog::keyboardKeyEvent(const CZKeyboardKeyEvent &e)
{
    // Not MDialog's: Return and Escape are keys like the others here
    if (!e.isPressed || e.isRepeat)
        return;

    const UInt32 code { Canonical(e.code) };
    const bool held[] { CZKeymap::CtrlHeld(), CZKeymap::AltHeld(), CZKeymap::ShiftHeld(), CZKeymap::SuperHeld() };
    m_keys.clear();

    for (size_t i = 0; i < std::size(Modifiers); i++)
        if (held[i] || code == Modifiers[i].first)
            m_keys.emplace_back(Modifiers[i].first);

    if (std::find(m_keys.begin(), m_keys.end(), code) == m_keys.end())
        m_keys.emplace_back(code);

    m_text.setText(Text(m_keys));
    m_text.setTextColor(AKTheme::Label);
    m_save->setEnabled(true);
}
