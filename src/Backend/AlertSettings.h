#ifndef ALERTSETTINGS_H
#define ALERTSETTINGS_H

#include <CZ/Settings/CZConfigSound.h>
#include <string>
#include <vector>

/// The alert and feedback sounds' settings, used by Crystals (which plays them).
struct AlertSettings : CZ::CZConfigSound
{
    static AlertSettings Load() noexcept { return { CZConfigSound::Load() }; }

    /// An alert sound: its name, as shown, and file.
    struct Sound { std::string id, name, path; };

    /// The alert sounds available (from the freedesktop sound theme).
    static const std::vector<Sound> &Sounds() noexcept;

    /// The file of @p id (empty if unknown).
    static std::string SoundPath(const std::string &id) noexcept;
};

#endif // ALERTSETTINGS_H
