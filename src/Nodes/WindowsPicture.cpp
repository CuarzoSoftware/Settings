#include <Nodes/WindowsPicture.h>
#include <CZ/AK/AKDraw.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/AK/Nodes/AKFormRow.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/skia/core/SkBlurTypes.h>
#include <CZ/skia/core/SkCanvas.h>
#include <CZ/skia/core/SkMaskFilter.h>
#include <CZ/skia/core/SkPath.h>
#include <CZ/skia/core/SkRRect.h>
#include <CZ/skia/effects/SkGradientShader.h>
#include <algorithm>

using namespace CZ;

static constexpr SkScalar DesktopW { WindowsPicture::DesktopW }, DesktopH { WindowsPicture::DesktopH };
static constexpr SkScalar DesktopRadius { 7.f };
static constexpr SkScalar Gap { 20.f };         // Between desktops
static constexpr SkScalar ArrowGap { 48.f };    // Between two with an arrow
static constexpr SkScalar MenuBarH { 6.f };
static constexpr SkScalar TitlebarH { 8.f };
static constexpr SkScalar TabBarH { 9.f };
static constexpr SkScalar WindowRadius { 3.5f };

// Between the menu bar and the dock: where snapped windows go
static const SkRect Area { SkRect::MakeLTRB(0.f, MenuBarH, DesktopW, DesktopH - 13.f) };

namespace
{
// Draws the pieces of the pictures, in the coordinates of the current desktop
struct Painter
{
    SkCanvas &c;
    const CZColorScheme scheme;
    const bool dark { scheme == CZColorScheme::Dark };

    SkPaint fill(SkColor color) const noexcept
    {
        SkPaint paint;
        paint.setAntiAlias(true);
        paint.setColor(color);
        return paint;
    }

    SkPaint stroke(SkColor color, SkScalar width) const noexcept
    {
        SkPaint paint { fill(color) };
        paint.setStyle(SkPaint::kStroke_Style);
        paint.setStrokeWidth(width);
        return paint;
    }

    void round(const SkRect &rect, SkScalar radius, const SkPaint &paint) const noexcept
    {
        c.drawRRect(SkRRect::MakeRectXY(rect, radius, radius), paint);
    }

    // The wallpaper, the menu bar and the dock. Everything until endDesktop() is clipped to it
    void beginDesktop(SkScalar x) const noexcept
    {
        c.save();
        c.translate(x, 0.f);
        c.save();
        c.clipRRect(SkRRect::MakeRectXY(SkRect::MakeWH(DesktopW, DesktopH), DesktopRadius, DesktopRadius), true);

        const SkPoint ends[] { { 0.f, 0.f }, { DesktopW, DesktopH } };
        const SkColor wallpaper[] { dark ? 0xFF1B3B6F : 0xFF6FA8F2, dark ? 0xFF2D1F4F : 0xFFB59CF0 };
        SkPaint paint;
        paint.setShader(SkGradientShader::MakeLinear(ends, wallpaper, nullptr, 2, SkTileMode::kClamp));
        c.drawRect(SkRect::MakeWH(DesktopW, DesktopH), paint);

        c.drawRect(SkRect::MakeWH(DesktopW, MenuBarH), fill(dark ? 0x8C1E1E1E : 0xA6F6F6F6));
        const SkPaint ink { fill(dark ? 0xB3FFFFFF : 0x8C000000) };
        c.drawCircle(6.5f, MenuBarH / 2.f, 1.3f, ink);

        for (const auto &[left, width] : { std::pair { 10.5f, 9.f }, { 22.f, 6.f }, { 30.5f, 6.f }, { DesktopW - 17.f, 11.f } })
            round(SkRect::MakeXYWH(left, MenuBarH / 2.f - 0.75f, width, 1.5f), 0.75f, ink);

        // The dock's apps
        static constexpr SkColor Apps[] { 0xFF0A84FF, 0xFF34C759, 0xFFFF9F0A, 0xFFFF453A, 0xFFBF5AF2 };
        static constexpr SkScalar App { 6.f }, Between { 2.f }, Pad { 2.f };
        const SkScalar width { std::size(Apps) * (App + Between) - Between + Pad * 2.f };
        const SkRect dock { SkRect::MakeXYWH((DesktopW - width) / 2.f, DesktopH - App - Pad * 2.f - 2.f, width, App + Pad * 2.f) };
        round(dock, 3.f, fill(dark ? 0x59FFFFFF : 0x8CFFFFFF));

        for (size_t i = 0; i < std::size(Apps); i++)
            round(SkRect::MakeXYWH(dock.left() + Pad + i * (App + Between), dock.top() + Pad, App, App), 1.6f, fill(Apps[i]));
    }

    void endDesktop() const noexcept
    {
        c.restore();
        round(SkRect::MakeWH(DesktopW, DesktopH).makeInset(0.5f, 0.5f), DesktopRadius - 0.5f, stroke(dark ? 0x33FFFFFF : 0x26000000, 1.f));
        c.restore();
    }

    // Its shape and shadow
    void frame(const SkRect &rect, bool lifted) const noexcept
    {
        SkPaint shadow { fill(lifted ? 0x66000000 : 0x40000000) };
        shadow.setMaskFilter(SkMaskFilter::MakeBlur(kNormal_SkBlurStyle, lifted ? 3.f : 1.5f));
        round(rect.makeOffset(0.f, lifted ? 2.5f : 1.f), WindowRadius, shadow);
        round(rect, WindowRadius, fill(dark ? 0xFF2C2C2E : 0xFFFFFFFF));
    }

    void outline(const SkRect &rect) const noexcept
    {
        round(rect.makeOutset(0.25f, 0.25f), WindowRadius + 0.25f, stroke(dark ? 0x40FFFFFF : 0x2E000000, 0.5f));
    }

    void buttons(SkScalar x, SkScalar y) const noexcept
    {
        static constexpr SkColor Colors[] { 0xFFFF5F57, 0xFFFEBC2E, 0xFF28C840 };

        for (int i = 0; i < 3; i++)
            c.drawCircle(x + i * 4.f, y, 1.35f, fill(Colors[i]));
    }

    // Lines of text, as many as fit
    void content(const SkRect &rect) const noexcept
    {
        static constexpr SkScalar Widths[] { 0.72f, 0.9f, 0.55f, 0.8f, 0.4f };
        const SkPaint text { fill(dark ? 0xFF545458 : 0xFFDCDCE0) };
        SkScalar y { rect.top() + 5.f };

        for (int i = 0; i < 5 && y + 2.f <= rect.bottom() - 4.f; i++, y += 5.f)
            round(SkRect::MakeXYWH(rect.left() + 5.f, y, (rect.width() - 10.f) * Widths[i], 2.f), 1.f, text);
    }

    SkColor titlebarColor() const noexcept { return dark ? 0xFF3A3A3C : 0xFFECECF0; }

    // lit: outlined, as Crystals does while a window is over its title bar
    void window(const SkRect &rect, bool lifted = false, bool lit = false) const noexcept
    {
        const SkRect bar { SkRect::MakeXYWH(rect.left(), rect.top(), rect.width(), TitlebarH) };
        frame(rect, lifted);
        c.save();
        c.clipRRect(SkRRect::MakeRectXY(rect, WindowRadius, WindowRadius), true);
        c.drawRect(bar, fill(titlebarColor()));
        c.restore();
        buttons(rect.left() + 4.5f, bar.centerY());
        content(SkRect::MakeLTRB(rect.left(), bar.bottom(), rect.right(), rect.bottom()));
        outline(rect);

        if (lit)
            landing(bar);
    }

    // Two windows as tabs: the bar with both, the first one shown
    void tabs(const SkRect &rect) const noexcept
    {
        const SkRect bar { SkRect::MakeXYWH(rect.left(), rect.top(), rect.width(), TabBarH) };
        frame(rect, false);
        c.save();
        c.clipRRect(SkRRect::MakeRectXY(rect, WindowRadius, WindowRadius), true);
        c.drawRect(bar, fill(dark ? 0xFF1C1C1E : 0xFFC9C9D0));

        const SkScalar width { (bar.width() - 16.f) / 2.f };
        static constexpr SkColor Icons[] { 0xFF0A84FF, 0xFFFF9F0A };

        for (int i = 0; i < 2; i++)
        {
            const SkRect tab { SkRect::MakeXYWH(bar.left() + 2.f + i * width, bar.top() + 2.f, width, TabBarH - 2.f) };

            if (i == 0)
            {
                // Its bottom meets the title bar
                round(SkRect::MakeLTRB(tab.left(), tab.top(), tab.right(), tab.bottom() + 3.f), 2.5f, fill(titlebarColor()));
            }

            round(SkRect::MakeXYWH(tab.left() + 3.f, tab.centerY() - 1.75f, 3.5f, 3.5f), 1.f, fill(Icons[i]));
            round(SkRect::MakeXYWH(tab.left() + 8.5f, tab.centerY() - 0.75f, width - 14.f, 1.5f), 0.75f,
                  fill(i == 0 ? (dark ? 0xCCFFFFFF : 0x99000000) : (dark ? 0x66FFFFFF : 0x4D000000)));
        }

        c.drawCircle(bar.right() - 9.f, bar.centerY(), 1.35f, fill(0xFFFEBC2E));
        c.drawCircle(bar.right() - 5.f, bar.centerY(), 1.35f, fill(0xFFFF5F57));

        const SkRect title { SkRect::MakeXYWH(rect.left(), bar.bottom(), rect.width(), TitlebarH) };
        c.drawRect(title, fill(titlebarColor()));
        c.restore();
        buttons(rect.left() + 4.5f, title.centerY());
        content(SkRect::MakeLTRB(rect.left(), title.bottom(), rect.right(), rect.bottom()));
        outline(rect);
    }

    // Where it would land (Crystals' preview)
    void landing(const SkRect &rect) const noexcept
    {
        const SkColor accent { AKTheme::ControlAccent.resolve(scheme) };
        round(rect, WindowRadius, fill(SkColorSetA(accent, 0x66)));
        round(rect.makeInset(0.5f, 0.5f), WindowRadius - 0.5f, stroke(accent, 1.f));
    }

    // The arrow, its tip at x, y
    void pointer(SkScalar x, SkScalar y) const noexcept
    {
        SkPath path;
        path.moveTo(0.f, 0.f);
        path.lineTo(0.f, 11.5f);
        path.lineTo(2.7f, 9.f);
        path.lineTo(4.6f, 13.2f);
        path.lineTo(6.6f, 12.3f);
        path.lineTo(4.8f, 8.2f);
        path.lineTo(8.4f, 8.2f);
        path.close();
        path.offset(x, y);

        SkPaint shadow { fill(0x66000000) };
        shadow.setMaskFilter(SkMaskFilter::MakeBlur(kNormal_SkBlurStyle, 1.f));
        c.drawPath(path.makeOffset(0.f, 1.f), shadow);

        SkPaint edge { stroke(SK_ColorWHITE, 2.f) };
        edge.setStrokeJoin(SkPaint::kRound_Join);
        c.drawPath(path, edge);
        c.drawPath(path, fill(SK_ColorBLACK));
    }

    void keycap(SkScalar x, SkScalar y) const noexcept
    {
        const SkRect key { SkRect::MakeXYWH(x, y, 24.f, 14.f) };
        round(key.makeOffset(0.f, 1.5f), 3.5f, fill(dark ? 0xFF000000 : 0xFF8E8E93));
        round(key, 3.5f, fill(dark ? 0xFF48484A : 0xFFFFFFFF));
        const SkFont font { AKDraw::Font(9.f, 600) };
        AKDraw::DrawText(c, "Alt", key.centerX(), AKDraw::CenterBaseline(font, key.top(), key.height()), font,
                         dark ? 0xE6FFFFFF : 0xCC000000, AKDraw::Align::Center);
    }

    // From one desktop to the next, its middle at x, y
    void arrow(SkScalar x, SkScalar y) const noexcept
    {
        SkPaint line { stroke(AKTheme::TertiaryLabel.resolve(scheme), 2.f) };
        line.setStrokeCap(SkPaint::kRound_Cap);
        line.setStrokeJoin(SkPaint::kRound_Join);
        SkPath path;
        path.moveTo(x - 9.f, y);
        path.lineTo(x + 9.f, y);
        path.moveTo(x + 4.f, y - 5.f);
        path.lineTo(x + 9.f, y);
        path.lineTo(x + 4.f, y + 5.f);
        c.drawPath(path, line);
    }
};
}

WindowsPicture::WindowsPicture(Kind kind, AKNode *parent) noexcept :
    AKCanvas(parent),
    m_kind(kind)
{
    setPassive();
    layout().setWidthPercent(100.f);
    layout().setHeight(DesktopH + Margin * 2.f);
    layout().setFlexShrink(0.f);
}

void WindowsPicture::draw(SkCanvas &canvas, const SkSize &size)
{
    const Painter p { canvas, colorScheme() };

    // A line under it, like the rows' separators
    canvas.drawRect(SkRect::MakeXYWH(AKFormRow::Padding, size.height() - 1.f, size.width() - AKFormRow::Padding * 2.f, 1.f),
                    p.fill(AKFormSection::CardBorder.resolve(p.scheme)));

    const SkScalar width { m_kind == Snapping ? DesktopW * 3.f + Gap * 2.f : DesktopW * 2.f + ArrowGap };
    const SkScalar scale { std::clamp((size.width() - AKFormRow::Padding * 2.f) / width, 0.1f, 1.f) };
    canvas.save();
    canvas.translate((size.width() - width * scale) / 2.f, (size.height() - DesktopH * scale) / 2.f);
    canvas.scale(scale, scale);

    const SkRect left { SkRect::MakeLTRB(Area.left(), Area.top(), Area.centerX(), Area.bottom()) };
    const SkRect right { SkRect::MakeLTRB(Area.centerX(), Area.top(), Area.right(), Area.bottom()) };
    const SkScalar second { DesktopW + ArrowGap };

    switch (m_kind)
    {
    case Snapping:
    {
        static constexpr SkScalar Step { DesktopW + Gap };

        p.beginDesktop(0.f); // Dragged to the left edge: the left half
        p.landing(left.makeInset(1.5f, 1.5f));
        p.window(SkRect::MakeXYWH(-24.f, 27.f, 62.f, 38.f), true);
        p.pointer(1.5f, 31.f);
        p.endDesktop();

        p.beginDesktop(Step); // Dragged to the menu bar: the whole area
        p.landing(Area.makeInset(1.5f, 1.5f));
        p.window(SkRect::MakeXYWH(37.f, MenuBarH + 1.f, 62.f, 38.f), true);
        p.pointer(70.f, 3.f);
        p.endDesktop();

        p.beginDesktop(Step * 2.f); // Alt held: the half under the pointer
        p.landing(right.makeInset(1.5f, 1.5f));
        p.window(SkRect::MakeXYWH(62.f, 20.f, 62.f, 38.f), true);
        p.pointer(94.f, 24.f);
        p.keycap(6.f, 50.f);
        p.endDesktop();
        break;
    }
    case Margins:
    {
        const auto windows = [&](SkScalar margin) {
            const SkScalar half { margin / 2.f }, middle { Area.centerY() };
            p.window(SkRect::MakeLTRB(left.left() + margin, left.top() + margin, left.right() - half, left.bottom() - margin));
            p.window(SkRect::MakeLTRB(right.left() + half, right.top() + margin, right.right() - margin, middle - half));
            p.window(SkRect::MakeLTRB(right.left() + half, middle + half, right.right() - margin, right.bottom() - margin));
        };

        p.beginDesktop(0.f);
        windows(0.f);
        p.endDesktop();

        p.arrow(DesktopW + ArrowGap / 2.f, DesktopH / 2.f);

        p.beginDesktop(second);
        windows(4.f);
        p.endDesktop();
        break;
    }
    case Tabs:
    {
        const SkRect target { SkRect::MakeXYWH(14.f, 18.f, 84.f, 50.f) };

        p.beginDesktop(0.f); // Dropped on the other window's title bar
        p.window(target, false, true);
        p.window(SkRect::MakeXYWH(56.f, 21.f, 62.f, 36.f), true);
        p.pointer(82.f, 23.f);
        p.endDesktop();

        p.arrow(DesktopW + ArrowGap / 2.f, DesktopH / 2.f);

        p.beginDesktop(second); // The two as tabs
        p.tabs(SkRect::MakeXYWH(22.f, 13.f, 92.f, 55.f));
        p.endDesktop();
        break;
    }
    }

    canvas.restore();
}
