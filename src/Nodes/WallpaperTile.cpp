#include <Nodes/WallpaperTile.h>
#include <Backend/ThumbnailLoader.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/Core/Events/CZPointerButtonEvent.h>
#include <CZ/Core/Events/CZColorSchemeEvent.h>
#include <CZ/Core/CZWeak.h>
#include <CZ/skia/core/SkCanvas.h>
#include <CZ/skia/core/SkPath.h>
#include <CZ/skia/core/SkRRect.h>
#include <CZ/skia/effects/SkGradientShader.h>
#include <linux/input-event-codes.h>
#include <cmath>

using namespace CZ;

// Rounded like macOS's wallpaper thumbnails
static constexpr SkScalar Radius { 6.f };

// Decoded for 2x screens (sharp there, and fine on 1x ones)
static constexpr Int32 DecodeScale { 2 };

WallpaperTile::WallpaperTile(ThumbnailLoader &loader, SkSize size, bool ring, AKNode *parent) noexcept :
    AKCanvas(parent),
    m_loader(loader),
    m_size(size),
    m_ring(ring)
{
    const SkScalar room { ring ? RingRoom * 2.f : 0.f };
    layout().setWidth(size.width() + room);
    layout().setHeight(size.height() + room);
    layout().setFlexShrink(0.f);
}

void WallpaperTile::load(const std::filesystem::path &path, sk_sp<SkImage> &image) noexcept
{
    image.reset();

    if (path.empty())
        return;

    const SkISize pixels { SkScalarCeilToInt(m_size.width() * DecodeScale), SkScalarCeilToInt(m_size.height() * DecodeScale) };
    CZWeak<WallpaperTile> weak { this };

    image = m_loader.load(path, pixels, [weak, path](sk_sp<SkImage> loaded){
        // Unless it shows another one meanwhile
        if (!weak)
            return;

        if (weak->m_dayPath == path)
            weak->m_day = loaded;

        if (weak->m_nightPath == path)
            weak->m_night = loaded;

        weak->redraw();
    });
}

void WallpaperTile::setPictures(const std::filesystem::path &day, const std::filesystem::path &night) noexcept
{
    m_kind = Kind::Pictures;

    if (m_dayPath != day || !m_day)
    {
        m_dayPath = day;
        load(day, m_day);
    }

    if (m_nightPath != night || (!night.empty() && !m_night))
    {
        m_nightPath = night;
        load(night, m_night);
    }

    redraw();
}

void WallpaperTile::setColor(SkColor color) noexcept
{
    m_kind = Kind::Color;
    m_color = color | 0xFF000000;
    redraw();
}

void WallpaperTile::setCustomColor() noexcept
{
    m_kind = Kind::Custom;
    redraw();
}

void WallpaperTile::setPreview(const std::filesystem::path &picture, AKPicture::Fit fit, SkColor color) noexcept
{
    m_kind = Kind::Preview;
    m_fit = fit;
    m_color = color | 0xFF000000;
    m_nightPath.clear();
    m_night.reset();

    if (m_dayPath != picture || !m_day)
    {
        m_dayPath = picture;
        load(picture, m_day);
    }

    redraw();
}

void WallpaperTile::setSelected(bool selected) noexcept
{
    if (m_selected == selected)
        return;

    m_selected = selected;
    redraw();
}

// Where @p image goes to show it in @p rect with @p fit
static SkRect Fitted(const SkImage &image, const SkRect &rect, AKPicture::Fit fit) noexcept
{
    if (fit == AKPicture::Fit::Fill)
        return rect;

    const SkScalar sx { rect.width() / image.width() }, sy { rect.height() / image.height() };
    const SkScalar s { fit == AKPicture::Fit::Contain ? std::min(sx, sy) : std::max(sx, sy) };
    const SkScalar w { image.width() * s }, h { image.height() * s };
    return SkRect::MakeXYWH(rect.centerX() - w * 0.5f, rect.centerY() - h * 0.5f, w, h);
}

void WallpaperTile::draw(SkCanvas &canvas, const SkSize &size)
{
    const CZColorScheme scheme { colorScheme() };
    const SkScalar room { m_ring ? RingRoom : 0.f };
    const SkRect rect { SkRect::MakeXYWH(room, room, size.width() - room * 2.f, size.height() - room * 2.f) };
    const SkRRect rrect { SkRRect::MakeRectXY(rect, Radius, Radius) };
    const SkSamplingOptions sampling { SkFilterMode::kLinear, SkMipmapMode::kLinear };
    SkPaint paint;
    paint.setAntiAlias(true);

    canvas.save();
    canvas.clipRRect(rrect, true);

    switch (m_kind)
    {
    case Kind::Color:
        paint.setColor(m_color);
        canvas.drawRect(rect, paint);
        break;
    case Kind::Custom:
    {
        // A color wheel
        const SkColor hues[] { 0xFFFF3B30, 0xFFFFCC00, 0xFF34C759, 0xFF00C7BE, 0xFF007AFF, 0xFFAF52DE, 0xFFFF2D55, 0xFFFF3B30 };
        paint.setShader(SkGradientShader::MakeSweep(rect.centerX(), rect.centerY(), hues, nullptr, std::size(hues)));
        canvas.drawRect(rect, paint);
        paint.setShader(nullptr);
        break;
    }
    case Kind::Preview:
        paint.setColor(m_color);
        canvas.drawRect(rect, paint);

        if (m_day)
            canvas.drawImageRect(m_day, Fitted(*m_day, rect, m_fit), sampling, &paint);
        else if (!m_dayPath.empty())
        {
            paint.setColor(AKTheme::SystemGray5.resolve(scheme));
            canvas.drawRect(rect, paint);
        }
        break;
    case Kind::Pictures:
        paint.setColor(AKTheme::SystemGray5.resolve(scheme));
        canvas.drawRect(rect, paint);

        if (m_day)
            canvas.drawImageRect(m_day, Fitted(*m_day, rect, AKPicture::Fit::Cover), sampling, &paint);

        // The night one below the diagonal from the top right corner to the bottom left one
        if (m_night)
        {
            SkPath half;
            half.moveTo(rect.right(), rect.top());
            half.lineTo(rect.right(), rect.bottom());
            half.lineTo(rect.left(), rect.bottom());
            half.close();
            canvas.save();
            canvas.clipPath(half, true);
            canvas.drawImageRect(m_night, Fitted(*m_night, rect, AKPicture::Fit::Cover), sampling, &paint);
            canvas.restore();
        }
        break;
    }

    canvas.restore();

    // A hairline, so light pictures don't melt into the window
    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(1.f);
    paint.setColor(AKTheme::QuaternaryLabel.resolve(scheme));
    canvas.drawRRect(SkRRect::MakeRectXY(rect.makeInset(0.5f, 0.5f), Radius - 0.5f, Radius - 0.5f), paint);

    if (m_ring && m_selected)
    {
        paint.setStrokeWidth(3.f);
        paint.setColor(AKTheme::ControlAccent.resolve(scheme));
        const SkRect ring { rect.makeOutset(RingRoom - 1.5f, RingRoom - 1.5f) };
        const SkScalar r { Radius + RingRoom - 1.5f };
        canvas.drawRRect(SkRRect::MakeRectXY(ring, r, r), paint);
    }
}

void WallpaperTile::pointerButtonEvent(const CZPointerButtonEvent &e)
{
    AKCanvas::pointerButtonEvent(e);

    if (e.button != BTN_LEFT)
        return;

    const bool clicked { !e.pressed && m_pressed };
    m_pressed = e.pressed;

    if (clicked && onClick)
        onClick();
}

void WallpaperTile::pointerLeaveEvent(const CZPointerLeaveEvent &e)
{
    AKCanvas::pointerLeaveEvent(e);
    m_pressed = false;
}

void WallpaperTile::colorSchemeEvent(const CZColorSchemeEvent &e)
{
    AKCanvas::colorSchemeEvent(e);
    redraw();
}
