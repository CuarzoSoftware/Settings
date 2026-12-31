#ifndef CZCONFIGLOCKSCREEN_H
#define CZCONFIGLOCKSCREEN_H

#include <CZ/Settings/Settings.h>
#include <filesystem>

/**
 * @brief The lock screen settings (System Settings > Lock Screen), read by Crystals when the computer goes
 *        to sleep and wakes up.
 *
 * In `cz-crystals/lockscreen.conf`, in CZPaths::Config().
 */
struct CZ::CZConfigLockScreen
{
    /// Never asks for the password after sleeping (see requirePasswordAfter).
    static constexpr int Never { -1 };

    /// Seconds asleep after which waking the computer asks for the password: 0 right away (the
    /// desktop is hidden before sleeping, and locked when it wakes up), or Never.
    int requirePasswordAfter { 0 };

    /// Where they're saved. Empty without a home.
    static std::filesystem::path FilePath() noexcept;

    /// The saved ones, the defaults for those that aren't.
    static CZConfigLockScreen Load(const std::filesystem::path &path = FilePath()) noexcept;

    /// @return false if they couldn't be written (the previous ones are kept).
    bool save(const std::filesystem::path &path = FilePath()) const noexcept;

    bool operator==(const CZConfigLockScreen &) const noexcept = default;
};

#endif // CZCONFIGLOCKSCREEN_H
