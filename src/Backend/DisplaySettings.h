#ifndef DISPLAYSETTINGS_H
#define DISPLAYSETTINGS_H

#include <filesystem>
#include <map>
#include <string>

namespace CZ { class MOutputHead; }

/**
 * @brief Per display settings that aren't part of an output configuration: whether a fractional
 *        scale is oversampled (on by default).
 *
 * Stored in `$XDG_CONFIG_HOME/cz-crystals/displays.conf`, watched and applied right away by Crystals
 * (see its DisplaySettings, keep both in sync). Displays are named as in Crystals' outputs.conf: their
 * make, model and serial number, else "Connector " and the connector's name (see Id()).
 */
struct DisplaySettings
{
    std::map<std::string, bool> oversampling; ///< Only those changed

    static std::filesystem::path FilePath() noexcept;
    static DisplaySettings Load() noexcept;
    bool save() const noexcept;

    /// Its name in the file.
    static std::string Id(const CZ::MOutputHead &head) noexcept;

    bool oversamplingEnabled(const CZ::MOutputHead &head) const noexcept;
    void setOversampling(const CZ::MOutputHead &head, bool enabled) noexcept;
};

#endif // DISPLAYSETTINGS_H
