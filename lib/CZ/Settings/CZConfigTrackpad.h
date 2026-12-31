#ifndef CZCONFIGTRACKPAD_H
#define CZCONFIGTRACKPAD_H

#include <CZ/Settings/Settings.h>
#include <filesystem>

/**
 * @brief The trackpad settings (System Settings > Trackpad), applied by Crystals right away.
 *
 * In `cz-crystals/trackpad.conf`, in CZPaths::Config().
 */
struct CZ::CZConfigTrackpad
{
    enum class SecondaryClick
    {
        TwoFingers,  ///< Click or tap with two fingers
        BottomRight, ///< Click in the bottom right corner
    };

    /// -1: slowest ... 1: fastest.
    double trackingSpeed { 0. };
    SecondaryClick secondaryClick { SecondaryClick::TwoFingers };
    bool tapToClick { false };
    bool naturalScrolling { true };

    /// Ignored while the keyboard is in use.
    bool disableWhileTyping { false };

    // The three finger swipes
    bool workspaceSwipe { true };       ///< Sideways: the next / previous desktop
    bool expose { true };               ///< Up: Exposé
    bool showDesktop { true };          ///< Down: the windows move aside

    /// Pinching with four fingers shows Launchpad (spreading them hides it).
    bool launchpad { true };

    /// Where they're saved. Empty without a home.
    static std::filesystem::path FilePath() noexcept;

    /// The saved ones, the defaults for those that aren't.
    static CZConfigTrackpad Load(const std::filesystem::path &path = FilePath()) noexcept;

    /// @return false if they couldn't be written (the previous ones are kept).
    bool save(const std::filesystem::path &path = FilePath()) const noexcept;

    bool operator==(const CZConfigTrackpad &) const noexcept = default;
};

#endif // CZCONFIGTRACKPAD_H
