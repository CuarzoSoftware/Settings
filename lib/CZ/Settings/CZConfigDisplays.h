#ifndef CZCONFIGDISPLAYS_H
#define CZCONFIGDISPLAYS_H

#include <CZ/Settings/Settings.h>
#include <filesystem>
#include <map>
#include <string>

/**
 * @brief The settings of each display that aren't part of an output configuration (System Settings >
 *        Displays), applied by Crystals right away.
 *
 * In `cz-crystals/displays.conf`, in CZPaths::Config(). Displays are named by their make, model and
 * serial number, else "Connector " and the connector's name.
 */
struct CZ::CZConfigDisplays
{
    /// Whether fractional scales are oversampled, by display. Only those changed.
    std::map<std::string, bool> oversampling;

    /// Whether @p display (its name in the file) is oversampled: true by default.
    bool oversampled(const std::string &display) const noexcept;

    /// Where they're saved. Empty without a home.
    static std::filesystem::path FilePath() noexcept;

    /// The saved ones, the defaults for those that aren't.
    static CZConfigDisplays Load(const std::filesystem::path &path = FilePath()) noexcept;

    /// @return false if they couldn't be written (the previous ones are kept).
    bool save(const std::filesystem::path &path = FilePath()) const noexcept;

    bool operator==(const CZConfigDisplays &) const noexcept = default;
};

#endif // CZCONFIGDISPLAYS_H
