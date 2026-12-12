#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <filesystem>
#include <string>

/**
 * @brief The graphics settings (Displays > Graphics).
 *
 * Stored in `$XDG_CONFIG_HOME/cz-crystals/graphics.conf` (`~/.config/cz-crystals/graphics.conf` by
 * default). Crystals applies them when the session starts (see its GraphicsSettings, keep both in
 * sync), and copies what it started with to `$XDG_RUNTIME_DIR/cz-crystals/graphics.conf`: when both
 * differ, logging out and back in is needed.
 */
struct GraphicsSettings
{
    std::string mainGPU { "auto" }; ///< "auto", or the PCI address (or DRM node) of the GPU Crystals renders with
    std::string graphicsAPI { "auto" }; ///< "auto", "gl", "vk" or "raster" (rendering on the CPU)
    int buffering { 3 };            ///< Images per screen: 2 (double) or 3 (triple)
    bool directScanout { true };    ///< Fullscreen windows may be presented directly
    bool legacyAPI { false };       ///< Legacy DRM API instead of the atomic one
    bool legacyCursor { true };     ///< The cursor moved with the legacy cursor calls (with the atomic API)

    static std::filesystem::path FilePath() noexcept;
    static std::filesystem::path AppliedPath() noexcept;
    static GraphicsSettings Load(const std::filesystem::path &path = FilePath()) noexcept;
    void save() const noexcept;

    /// What the running session uses (false if Crystals didn't record it, e.g. an older version:
    /// it runs with the defaults then).
    static bool LoadApplied(GraphicsSettings &applied) noexcept;

    bool operator==(const GraphicsSettings &other) const noexcept = default;
};

#endif // GRAPHICS_H
