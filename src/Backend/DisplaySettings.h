#ifndef DISPLAYSETTINGS_H
#define DISPLAYSETTINGS_H

#include <CZ/Settings/CZConfigDisplays.h>
#include <string>

namespace CZ { class MOutputHead; }

/// Per display settings that aren't part of an output configuration, applied by Crystals right away.
struct DisplaySettings : CZ::CZConfigDisplays
{
    static DisplaySettings Load() noexcept { return { CZConfigDisplays::Load() }; }

    /// Its name in the file.
    static std::string Id(const CZ::MOutputHead &head) noexcept;

    bool oversamplingEnabled(const CZ::MOutputHead &head) const noexcept;
    void setOversampling(const CZ::MOutputHead &head, bool enabled) noexcept;
};

#endif // DISPLAYSETTINGS_H
