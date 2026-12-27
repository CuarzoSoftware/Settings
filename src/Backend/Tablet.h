#ifndef TABLET_H
#define TABLET_H

#include <CZ/Core/Cuarzo.h>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

/**
 * @brief The graphics tablet settings, the same for all tablets.
 *
 * Stored in `$XDG_CONFIG_HOME/cz-crystals/tablet.conf` (`~/.config/cz-crystals/tablet.conf` by
 * default). Crystals watches it and applies it right away (see its TabletSettings, which describes the
 * file: keep both in sync).
 */
struct TabletSettings
{
    /// What a button does.
    struct Action
    {
        enum Type
        {
            App, ///< What the app wants (only those of the pad)
            RightClick, MiddleClick, ///< Only those of pens
            Expose, ShowDesktop, Launchpad,
            Keys, ///< Presses some keys
            None
        };

        Type type { App };
        std::vector<CZ::UInt32> keys; ///< Their evdev codes, with Keys

        bool operator==(const Action &) const noexcept = default;
    };

    std::string display;            ///< The name of the output (e.g. DP-1), empty: the one with the pointer
    bool keepProportions { false }; ///< Only the part of the tablet with the shape of the screen
    double tipFeel { 0. };          ///< -1: soft … 1: firm
    Action lowerButton { Action::RightClick, {} };
    Action upperButton { Action::MiddleClick, {} };
    std::map<CZ::UInt32, Action> padButtons; ///< By index, those that aren't there: App

    static std::filesystem::path FilePath() noexcept;
    static TabletSettings Load() noexcept;
    void save() const noexcept;
};

#endif // TABLET_H
