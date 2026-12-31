#ifndef CZCONFIGGRAPHICS_H
#define CZCONFIGGRAPHICS_H

#include <CZ/Settings/Settings.h>
#include <filesystem>
#include <string>

/**
 * @brief The graphics settings (System Settings > Displays > Graphics), applied by Crystals when the
 *        session starts.
 *
 * In `cz-crystals/graphics.conf`, in CZPaths::Config(). Crystals copies the ones it started with to
 * AppliedPath(): if they differ, logging out and back in is needed.
 */
struct CZ::CZConfigGraphics
{
    /// "auto", or the PCI address (or DRM node) of the GPU Crystals renders with.
    std::string mainGPU { "auto" };

    /// "auto", "gl", "vk" or "raster" (rendering on the CPU).
    std::string graphicsAPI { "auto" };

    /// Images per screen: 2 (double) or 3 (triple).
    int buffering { 3 };

    /// Fullscreen windows may be presented directly.
    bool directScanout { true };

    /// The legacy DRM API instead of the atomic one.
    bool legacyAPI { false };

    /// The cursor is moved with the legacy cursor calls (with the atomic API).
    bool legacyCursor { true };

    /// Where Crystals copies those it started with. Empty without `$XDG_RUNTIME_DIR`.
    static std::filesystem::path AppliedPath() noexcept;

    /// Where they're saved. Empty without a home.
    static std::filesystem::path FilePath() noexcept;

    /// The saved ones, the defaults for those that aren't.
    static CZConfigGraphics Load(const std::filesystem::path &path = FilePath()) noexcept;

    /// @return false if they couldn't be written (the previous ones are kept).
    bool save(const std::filesystem::path &path = FilePath()) const noexcept;

    bool operator==(const CZConfigGraphics &) const noexcept = default;
};

#endif // CZCONFIGGRAPHICS_H
