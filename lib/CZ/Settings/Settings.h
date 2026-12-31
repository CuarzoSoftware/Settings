#ifndef CZ_SETTINGS_H
#define CZ_SETTINGS_H

#include <CZ/Core/Cuarzo.h>

/**
 * @brief The files System Settings writes and the rest of the desktop reads.
 *
 * Each struct is a file: what is in it, its defaults and its limits.
 */
namespace CZ
{
    struct CZConfigAccessibility;
    struct CZConfigDisplays;
    struct CZConfigGraphics;
    struct CZConfigInputMethod;
    struct CZConfigKeyboard;
    struct CZConfigLockScreen;
    struct CZConfigMouse;
    struct CZConfigSound;
    struct CZConfigTablet;
    struct CZConfigTrackpad;
    struct CZConfigWindows;
}

#endif // CZ_SETTINGS_H
