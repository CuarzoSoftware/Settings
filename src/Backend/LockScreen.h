#ifndef LOCKSCREEN_H
#define LOCKSCREEN_H

#include <filesystem>

/**
 * @brief The lock screen settings.
 *
 * Stored in `$XDG_CONFIG_HOME/cz-crystals/lockscreen.conf` (`~/.config/cz-crystals/lockscreen.conf`
 * by default). Crystals reads it when the computer goes to sleep and wakes up (see its SleepLock,
 * keep both in sync).
 */
struct LockScreenSettings
{
    /// Never asks for the password after sleeping (see requirePasswordAfter).
    static constexpr int Never { -1 };

    /// Seconds asleep after which waking the computer asks for the password: 0 right away (the
    /// desktop is hidden before sleeping, and locked when it wakes up), or Never.
    int requirePasswordAfter { 0 };

    static std::filesystem::path FilePath() noexcept;
    static LockScreenSettings Load() noexcept;
    void save() const noexcept;
};

#endif // LOCKSCREEN_H
