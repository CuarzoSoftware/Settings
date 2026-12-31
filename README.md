# Settings

<p align="left">
  <a href="https://github.com/CuarzoSoftware/Settings/blob/main/LICENSE">
    <img src="https://img.shields.io/badge/license-LGPLv2.1-blue.svg" alt="Settings is released under the LGPLv2.1 license." />
  </a>
  <a href="https://github.com/CuarzoSoftware/Settings">
    <img src="https://img.shields.io/badge/version-0.1.0-brightgreen" alt="Current Settings version." />
  </a>
</p>

> This project is part of the [Cuarzo Framework](https://cuarzosoftware.github.io/CuarzoSoftware/). Follow the instructions there to build and install it.

System Settings for Cuarzo OS (`cz-settings`), built on Marco and Kay, like macOS's System
Settings: a window with a sidebar (search field, the user's picture and name, and the sections of
settings) and the selected section's pane next to it, with back and forward navigation.

### Panes

- **Wi-Fi** (NetworkManager): turning Wi-Fi on and off, the network it's connected to (status,
  security, details: IP address, router, hardware address), known networks (Auto-Join, forget)
  and the other networks in range (joining them, asking for their password).
- **Mouse** (Crystals): tracking speed, natural scrolling, double click speed and scrolling speed.
  Saved to `~/.config/cz-crystals/mouse.conf`: Crystals applies the tracking and scrolling ones right
  away, Cuarzo and Qt apps (with the Cuarzo platform theme) the double click speed, which GTK apps
  get through `gsettings` (`org.gnome.desktop.peripherals.mouse double-click`).
- **Keyboard** (Crystals): key repeat, the keyboard backlight, the input sources (layouts) and the
  input method, to write in Chinese, Japanese, Korean...: none, IBus or Fcitx 5 (if installed), or
  the command of another one. The input method is saved to `~/.config/cz-text-input/settings.conf`
  and run by [TextInput](https://github.com/CuarzoSoftware/TextInput), right away.
- **Trackpad** (Crystals): tracking speed, secondary click (two fingers or the bottom right
  corner), tap to click, natural scrolling, disable while typing, the three finger swipes (between desktops, Exposé
  and Show Desktop) and the four finger pinch (Launchpad). Saved to `~/.config/cz-crystals/trackpad.conf`, which Crystals applies right away.
- **Tablet** (Crystals): the display graphics tablets cover, keeping its proportions, how firmly the
  pen has to be pressed, and what the buttons of the pen and the tablet do (clicks, keystrokes,
  Exposé, Show Desktop and Launchpad). Saved to `~/.config/cz-crystals/tablet.conf`, which Crystals
  applies right away.
- **General**: the default web browser, saved to the standard `~/.config/mimeapps.list`, and the default
  terminal, saved to `~/.config/xdg-terminals.list`.
- **Desktop & Dock** (Crystals): window snapping and tabs.
- **Accessibility** (Crystals): zoom, scrolling while holding a modifier key (Super, the
  default, Control or Alt) zooms the screen under the cursor in and out. For debugging, it can also
  make Crystals render only the new damage of each frame, over black. Saved to
  `~/.config/cz-crystals/accessibility.conf`, which Crystals applies right away.
- **Lock Screen** (Crystals): how long the computer must sleep before waking it asks for the
  password (Immediately, the default, to 8 hours, or Never), like macOS's. Immediately: the screens
  go black (and take no input) before it sleeps, and the lock screen opens when it wakes up. Saved to `~/.config/cz-crystals/lockscreen.conf`, read by Crystals
  each time it sleeps and wakes up.
- **Internet Accounts**: the mail (IMAP, POP) and CalDAV accounts apps use, and which apps may use
  them. Accounts can be exported to a configuration profile (`.mobileconfig`, the format of macOS
  and iOS) and imported from one, without their passwords: importing asks for them.

The other sections show a placeholder for now.

### Library

`libcz-settings` (`#include <CZ/Settings/CZConfigMouse.h>`, pkg-config `cz-settings`) reads and writes the
settings files, so the app and those that read them (Crystals, TextInput) agree on their names, defaults
and limits. It's in `lib/` and only depends on Core. To build it without the app:

```
meson setup build -Dwith_settings=false
```

Its unit tests need GoogleTest: `-Dtests=enabled`.

### Requirements

- NetworkManager (system D-Bus) for the Wi-Fi pane, and `nmcli` to change Auto-Join.
