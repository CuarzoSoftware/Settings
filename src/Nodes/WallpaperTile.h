#ifndef WALLPAPERTILE_H
#define WALLPAPERTILE_H

#include <CZ/AK/Nodes/AKCanvas.h>
#include <CZ/AK/AKPicture.h>
#include <filesystem>
#include <functional>

class ThumbnailLoader;

/**
 * @brief A wallpaper in the Wallpaper pane: a rounded thumbnail of a picture, of a day and night
 *        pair (split diagonally: the night one bottom right), of a color, or the "Custom Color"
 *        one (a color wheel). Selected, an accent ring around it (like macOS's).
 *
 * As the pane's preview of the desktop (setPreview()), the picture is fitted like on the screen,
 * the color around it.
 *
 * The pictures are decoded in the background (see ThumbnailLoader): a gray placeholder meanwhile.
 */
class WallpaperTile final : public CZ::AKCanvas
{
public:
    /// The ring's room around the thumbnail (also with @p ring false, nothing then).
    static constexpr SkScalar RingRoom { 4.f };

    /// A @p size thumbnail (with RingRoom around if @p ring).
    WallpaperTile(ThumbnailLoader &loader, SkSize size, bool ring, CZ::AKNode *parent = nullptr) noexcept;

    /// Shows @p day (and @p night, diagonally, if not empty).
    void setPictures(const std::filesystem::path &day, const std::filesystem::path &night = {}) noexcept;

    /// Shows @p color.
    void setColor(SkColor color) noexcept;

    /// The Custom Color tile: a color wheel.
    void setCustomColor() noexcept;

    /// Shows the desktop: @p picture (none: just @p color) fitted with @p fit over @p color.
    void setPreview(const std::filesystem::path &picture, CZ::AKPicture::Fit fit, SkColor color) noexcept;

    void setSelected(bool selected) noexcept;
    bool selected() const noexcept { return m_selected; }

    /// Clicked.
    std::function<void()> onClick;

protected:
    void draw(SkCanvas &canvas, const SkSize &size) override;
    void pointerButtonEvent(const CZ::CZPointerButtonEvent &e) override;
    void pointerLeaveEvent(const CZ::CZPointerLeaveEvent &e) override;
    void colorSchemeEvent(const CZ::CZColorSchemeEvent &e) override;

private:
    enum class Kind { Pictures, Color, Custom, Preview };

    void load(const std::filesystem::path &path, sk_sp<SkImage> &image) noexcept;

    ThumbnailLoader &m_loader;
    SkSize m_size;
    bool m_ring;
    Kind m_kind { Kind::Color };
    std::filesystem::path m_dayPath, m_nightPath;
    sk_sp<SkImage> m_day, m_night;
    CZ::AKPicture::Fit m_fit { CZ::AKPicture::Fit::Cover };
    SkColor m_color { SK_ColorBLACK };
    bool m_selected { false };
    bool m_pressed { false };
};

#endif // WALLPAPERTILE_H
