#ifndef CZCONFIGTABLET_H
#define CZCONFIGTABLET_H

#include <CZ/Settings/Settings.h>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

/**
 * @brief The graphics tablet settings (System Settings > Tablet), the same for all tablets, applied by
 *        Crystals right away.
 *
 * In `cz-crystals/tablet.conf`, in CZPaths::Config(). Buttons are written as the names of
 * Action::Type, with the codes of the keys after `Keys` (e.g. `Keys 29 44`: Ctrl+Z).
 */
struct CZ::CZConfigTablet
{
    /// What a button does.
    struct Action
    {
        enum Type
        {
            App,         ///< What the app wants
            RightClick,  ///< Only those of pens
            MiddleClick, ///< Only those of pens
            Expose,
            ShowDesktop,
            Launchpad,
            Keys,        ///< Presses some keys, until it's released
            None
        };

        Type type { App };

        /// Their evdev codes, with Keys. At most MaxKeys.
        std::vector<UInt32> keys;

        bool operator==(const Action &) const noexcept = default;
    };

    /// Keyboards don't have more.
    static constexpr size_t MaxKeys { 8 };

    /// The name of the output tablets cover (e.g. DP-1), empty: the one with the cursor.
    std::string display;

    /// Only the part of the tablet with the shape of the screen is used.
    bool keepProportions { false };

    /// How firmly pens have to be pressed, -1: soft ... 1: firm.
    double tipFeel { 0. };

    // The buttons of pens
    Action lowerButton { Action::RightClick, {} };
    Action upperButton { Action::MiddleClick, {} };

    /// Those of the pad, by index (from 0). App if they aren't there.
    std::map<UInt32, Action> padButtons;

    /// Where they're saved. Empty without a home.
    static std::filesystem::path FilePath() noexcept;

    /// The saved ones, the defaults for those that aren't.
    static CZConfigTablet Load(const std::filesystem::path &path = FilePath()) noexcept;

    /// @return false if they couldn't be written (the previous ones are kept).
    bool save(const std::filesystem::path &path = FilePath()) const noexcept;

    bool operator==(const CZConfigTablet &) const noexcept = default;
};

#endif // CZCONFIGTABLET_H
