#ifndef CZCONFIGMOUSE_H
#define CZCONFIGMOUSE_H

#include <CZ/Settings/Settings.h>
#include <filesystem>

/**
 * @brief The mouse settings (System Settings > Mouse).
 *
 * In `cz-crystals/mouse.conf`, in CZPaths::Config(). Crystals applies the tracking and scrolling ones
 * right away, and apps read the double click time (see CZMouseSettings).
 */
struct CZ::CZConfigMouse
{
    /// -1: slowest ... 1: fastest.
    double trackingSpeed { 0. };
    bool naturalScrolling { true };

    /// Longest time between the two presses of a double click (100 ... 5000).
    int doubleClickMs { 400 };

    /// What the wheel scrolls is multiplied by it (0.25 ... 4).
    double scrollSpeed { 1. };

    /// Where they're saved. Empty without a home.
    static std::filesystem::path FilePath() noexcept;

    /// The saved ones, the defaults for those that aren't.
    static CZConfigMouse Load(const std::filesystem::path &path = FilePath()) noexcept;

    /// @return false if they couldn't be written (the previous ones are kept).
    bool save(const std::filesystem::path &path = FilePath()) const noexcept;

    bool operator==(const CZConfigMouse &) const noexcept = default;
};

#endif // CZCONFIGMOUSE_H
