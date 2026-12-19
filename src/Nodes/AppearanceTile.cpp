#include <Nodes/AppearanceTile.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/Core/Events/CZPointerButtonEvent.h>
#include <CZ/Core/Events/CZColorSchemeEvent.h>
#include <CZ/skia/core/SkCanvas.h>
#include <CZ/skia/core/SkPath.h>
#include <CZ/skia/core/SkRRect.h>
#include <CZ/skia/effects/SkGradientShader.h>
#include <linux/input-event-codes.h>

using namespace CZ;

static constexpr SkScalar Radius { 6.f };

AppearanceTile::AppearanceTile(Kind kind, AKNode *parent) noexcept :
    AKCanvas(parent),
    m_kind(kind)
{
    layout().setWidth(Size.width() + RingRoom * 2.f);
    layout().setHeight(Size.height() + RingRoom * 2.f);
    layout().setFlexShrink(0.f);
}

void AppearanceTile::setSelected(bool selected) noexcept
{
    if (m_selected == selected)
        return;

    m_selected = selected;
    redraw();
}

// A desktop with a window (a sidebar, the window buttons and a few lines of content)
static void DrawDesktop(SkCanvas &canvas, const SkRect &rect, bool dark) noexcept
{
    SkPaint paint;
    paint.setAntiAlias(true);

    const SkPoint ends[] { { rect.left(), rect.top() }, { rect.right(), rect.bottom() } };
    const SkColor desktop[] { dark ? 0xFF1B3B6F : 0xFF6FA8F2, dark ? 0xFF2D1F4F : 0xFFB59CF0 };
    paint.setShader(SkGradientShader::MakeLinear(ends, desktop, nullptr, 2, SkTileMode::kClamp));
    canvas.drawRect(rect, paint);
    paint.setShader(nullptr);

    const SkRect window { SkRect::MakeXYWH(rect.left() + rect.width() * 0.2f, rect.top() + rect.height() * 0.22f,
                                           rect.width() * 0.68f, rect.height() * 0.62f) };
    const SkRRect windowShape { SkRRect::MakeRectXY(window, 3.f, 3.f) };

    paint.setColor(dark ? 0xFF2C2C2E : 0xFFFFFFFF);
    canvas.drawRRect(windowShape, paint);

    canvas.save();
    canvas.clipRRect(windowShape, true);
    paint.setColor(dark ? 0xFF3A3A3C : 0xFFE8E8ED);
    canvas.drawRect(SkRect::MakeXYWH(window.left(), window.top(), window.width() * 0.3f, window.height()), paint);
    canvas.restore();

    const SkColor buttons[] { 0xFFFF5F57, 0xFFFEBC2E, 0xFF28C840 };

    for (int i = 0; i < 3; i++)
    {
        paint.setColor(buttons[i]);
        canvas.drawCircle(window.left() + 3.5f + i * 3.5f, window.top() + 3.5f, 1.1f, paint);
    }

    // Lines of text
    paint.setColor(dark ? 0xFF636366 : 0xFFD1D1D6);
    const SkScalar left { window.left() + window.width() * 0.38f };

    for (int i = 0; i < 3; i++)
        canvas.drawRRect(SkRRect::MakeRectXY(SkRect::MakeXYWH(left, window.top() + 7.f + i * 5.f,
                                                              window.width() * (i == 2 ? 0.3f : 0.5f), 2.f), 1.f, 1.f), paint);
}

void AppearanceTile::draw(SkCanvas &canvas, const SkSize &size)
{
    const CZColorScheme scheme { colorScheme() };
    const SkRect rect { SkRect::MakeXYWH(RingRoom, RingRoom, size.width() - RingRoom * 2.f, size.height() - RingRoom * 2.f) };
    const SkRRect rrect { SkRRect::MakeRectXY(rect, Radius, Radius) };
    SkPaint paint;
    paint.setAntiAlias(true);

    canvas.save();
    canvas.clipRRect(rrect, true);
    DrawDesktop(canvas, rect, m_kind == Kind::Dark);

    // Auto: the dark one on the right half
    if (m_kind == Kind::Auto)
    {
        canvas.clipRect(SkRect::MakeLTRB(rect.centerX(), rect.top(), rect.right(), rect.bottom()));
        DrawDesktop(canvas, rect, true);
    }

    canvas.restore();

    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(1.f);
    paint.setColor(AKTheme::QuaternaryLabel.resolve(scheme));
    canvas.drawRRect(SkRRect::MakeRectXY(rect.makeInset(0.5f, 0.5f), Radius - 0.5f, Radius - 0.5f), paint);

    if (m_selected)
    {
        paint.setStrokeWidth(3.f);
        paint.setColor(AKTheme::ControlAccent.resolve(scheme));
        const SkScalar r { Radius + RingRoom - 1.5f };
        canvas.drawRRect(SkRRect::MakeRectXY(rect.makeOutset(RingRoom - 1.5f, RingRoom - 1.5f), r, r), paint);
    }
}

void AppearanceTile::pointerButtonEvent(const CZPointerButtonEvent &e)
{
    AKCanvas::pointerButtonEvent(e);

    if (e.button != BTN_LEFT)
        return;

    const bool clicked { !e.pressed && m_pressed };
    m_pressed = e.pressed;

    if (clicked && onClick)
        onClick();
}

void AppearanceTile::pointerLeaveEvent(const CZPointerLeaveEvent &e)
{
    AKCanvas::pointerLeaveEvent(e);
    m_pressed = false;
}

void AppearanceTile::colorSchemeEvent(const CZColorSchemeEvent &e)
{
    AKCanvas::colorSchemeEvent(e);
    redraw();
}
