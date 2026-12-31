#ifndef CZCONFIGSOUND_H
#define CZCONFIGSOUND_H

#include <CZ/Settings/Settings.h>
#include <filesystem>
#include <string>

/**
 * @brief The settings of alerts and sound effects (System Settings > Sound), read by Crystals each time it
 *        plays one.
 *
 * In `cz-crystals/sound.conf`, in CZPaths::Config().
 */
struct CZ::CZConfigSound
{
    /// The alert sound: a name of the sound theme (or a path).
    std::string sound { "bell" };

    /// The output (PipeWire node name) for alerts. Empty: the default one.
    std::string device;

    /// Of alerts, 0 ... 1.
    float volume { 0.75f };

    /// Played when Crystals starts.
    bool startupSound { false };

    /// Crystals' own sound effects.
    bool interfaceSounds { true };

    /// Played when the volume keys change the volume.
    bool volumeFeedback { true };

    /// Where they're saved. Empty without a home.
    static std::filesystem::path FilePath() noexcept;

    /// The saved ones, the defaults for those that aren't.
    static CZConfigSound Load(const std::filesystem::path &path = FilePath()) noexcept;

    /// @return false if they couldn't be written (the previous ones are kept).
    bool save(const std::filesystem::path &path = FilePath()) const noexcept;

    bool operator==(const CZConfigSound &) const noexcept = default;
};

#endif // CZCONFIGSOUND_H
