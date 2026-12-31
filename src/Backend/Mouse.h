#ifndef MOUSE_H
#define MOUSE_H

#include <CZ/Settings/CZConfigMouse.h>

/// The mouse settings, applied by Crystals and the apps.
struct MouseSettings : CZ::CZConfigMouse
{
    static MouseSettings Load() noexcept { return { CZConfigMouse::Load() }; }

    /// Tells the other toolkits the double click time: GTK apps (Firefox and Chromium ones too)
    /// follow GNOME's `org.gnome.desktop.peripherals.mouse double-click` setting. Qt apps read
    /// the file (see cz-qtcuarzo), like Cuarzo's.
    void exportDoubleClick() const noexcept;
};

#endif // MOUSE_H
