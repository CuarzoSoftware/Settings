#include <Nodes/WindowsPicture.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKPath.h>
#include <CZ/AK/Nodes/AKRoundSolidColor.h>
#include <CZ/AK/Nodes/AKSolidColor.h>
#include <CZ/AK/Nodes/AKText.h>

using namespace CZ;

// A small screen (logical px): a 3440 x 1440 monitor, its menu bar
static constexpr int ScreenW { 150 }, ScreenH { 63 }, MenuBarH { 3 };
static constexpr int Full { ScreenH - MenuBarH }, Half { Full / 2 };

static const CZAdaptiveColor Sky        { 0xFFBEDDF3, 0xFF2B4A63 };
static const CZAdaptiveColor MenuBar    { 0xBFF6F6F6, 0x99282828 };
static const CZAdaptiveColor Window     { 0xFFFFFFFF, 0xFF3A3A3C };
static const CZAdaptiveColor WindowBar  { 0xFFE4E4E4, 0xFF505052 };
static const CZAdaptiveColor WindowEdge { 0x26000000, 0x40000000 };
static const CZAdaptiveColor LitBar     { 0xFF7FB2FF, 0xFF3D7BE0 };   // A title bar a window is dropped on
static const CZAdaptiveColor Preview    { 0x592F7BFF, 0x592F7BFF };   // Crystals' preview: blue at 35%, a lighter edge
static const CZAdaptiveColor PreviewEdge{ 0xE678AAFF, 0xE678AAFF };
static const CZAdaptiveColor GroupBar   { 0xFFD2D2D2, 0xFF505052 };
static const CZAdaptiveColor Ink        { 0x73000000, 0x8CFFFFFF };

template <class T, class... Args>
T *WindowsPicture::make(Args&&... args) noexcept
{
    auto node { std::make_unique<T>(std::forward<Args>(args)...) };
    T *raw { node.get() };
    raw->setPassive();
    m_nodes.push_back(std::move(node));
    return raw;
}

static void Place(AKNode *node, int x, int y, int w, int h) noexcept
{
    node->layout().setPositionType(YGPositionTypeAbsolute);
    node->layout().setPosition(YGEdgeLeft, x);
    node->layout().setPosition(YGEdgeTop, y);
    node->layout().setWidth(w);
    node->layout().setHeight(h);
}

AKNode *WindowsPicture::screen() noexcept
{
    auto *s { make<AKRoundSolidColor>(Sky, CZBorderRadius(4), &m_row) };
    s->setStrokeColor(WindowEdge);
    s->setStrokeWidth(1);
    s->enableChildrenClipping(true);
    s->layout().setWidth(ScreenW);
    s->layout().setHeight(ScreenH);
    Place(make<AKSolidColor>(MenuBar, s), 0, 0, ScreenW, MenuBarH);
    return s;
}

void WindowsPicture::window(AKNode *screen, int x, int y, int w, int h, Bar bar) noexcept
{
    auto *win { make<AKRoundSolidColor>(Window, CZBorderRadius(2), screen) };
    win->setStrokeColor(WindowEdge);
    win->setStrokeWidth(1);
    win->enableChildrenClipping(true);
    Place(win, x, y, w, h);
    Place(make<AKSolidColor>(bar == Lit ? LitBar : bar == Plain ? Window : WindowBar, win), 0, 0, w, 5);
}

void WindowsPicture::preview(AKNode *screen, int x, int y, int w, int h) noexcept
{
    auto *p { make<AKRoundSolidColor>(Preview, CZBorderRadius(3), screen) };
    p->setStrokeColor(PreviewEdge);
    p->setStrokeWidth(1);
    Place(p, x, y, w, h);
}

void WindowsPicture::pointer(AKNode *screen, int x, int y) noexcept
{
    // The arrow, white around black
    SkPath outer, inner;
    outer.moveTo(0, 0); outer.lineTo(0, 11); outer.lineTo(3, 8.5f); outer.lineTo(5, 12.5f); outer.lineTo(7, 11.5f); outer.lineTo(5.2f, 7.6f); outer.lineTo(9, 7.6f); outer.close();
    inner.moveTo(1, 1.8f); inner.lineTo(1, 9.2f); inner.lineTo(3.2f, 7.2f); inner.lineTo(5.1f, 11.1f); inner.lineTo(5.9f, 10.7f); inner.lineTo(4.1f, 6.7f); inner.lineTo(6.9f, 6.7f); inner.close();
    auto *o { make<AKPath>(outer, screen) };
    o->setColor(CZAdaptiveColor(0xFFFFFFFF, 0xFFFFFFFF));
    o->layout().setPositionType(YGPositionTypeAbsolute);
    o->layout().setPosition(YGEdgeLeft, x);
    o->layout().setPosition(YGEdgeTop, y);
    auto *i { make<AKPath>(inner, screen) };
    i->setColor(CZAdaptiveColor(0xFF000000, 0xFF000000));
    i->layout().setPositionType(YGPositionTypeAbsolute);
    i->layout().setPosition(YGEdgeLeft, x + 1);
    i->layout().setPosition(YGEdgeTop, y + 1.8f);
}

void WindowsPicture::keycap(AKNode *screen, int x, int y) noexcept
{
    auto *cap { make<AKRoundSolidColor>(CZAdaptiveColor(0xFFFFFFFF, 0xFFFFFFFF), CZBorderRadius(2), screen) };
    Place(cap, x, y, 17, 11);
    auto *t { make<AKText>("Alt", cap) };
    t->setFontSize(8);
    t->setFontStyle(SkFontStyle(SkFontStyle::kSemiBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant));
    t->setTextColor(CZAdaptiveColor(0xBF000000, 0xBF000000));
    t->layout().setPositionType(YGPositionTypeAbsolute);
    t->layout().setPosition(YGEdgeLeft, 2);
    t->layout().setPosition(YGEdgeTop, 0);
}

void WindowsPicture::arrow() noexcept
{
    SkPath p;
    p.moveTo(0, 5.2f); p.lineTo(10, 5.2f); p.lineTo(10, 2); p.lineTo(15, 6.5f); p.lineTo(10, 11); p.lineTo(10, 7.8f); p.lineTo(0, 7.8f); p.close();
    auto *a { make<AKPath>(p, &m_row) };
    a->setColor(Ink);
}

WindowsPicture::WindowsPicture(Kind kind, AKNode *parent) noexcept :
    AKContainer(YGFlexDirectionColumn, false, parent),
    m_row(YGFlexDirectionRow, false, this)
{
    setPassive();
    m_row.setPassive();
    layout().setHeight(ScreenH + 24);
    layout().setJustifyContent(YGJustifyCenter);
    layout().setAlignItems(YGAlignCenter);
    m_row.layout().setAlignItems(YGAlignCenter);
    m_row.layout().setGap(YGGutterColumn, 14);

    // A line under it, like the rows' separators
    auto *line { make<AKSolidColor>(AKFormSection::CardBorder, this) };
    line->layout().setPositionType(YGPositionTypeAbsolute);
    line->layout().setPosition(YGEdgeLeft, AKFormRow::Padding);
    line->layout().setPosition(YGEdgeRight, AKFormRow::Padding);
    line->layout().setPosition(YGEdgeBottom, 0);
    line->layout().setHeight(1);

    switch (kind)
    {
    case Snapping:
    {
        AKNode *edge { screen() };   // Dragged to the left edge: the left half
        preview(edge, 0, MenuBarH, ScreenW / 2, Full);
        window(edge, 14, 18, 52, 34);
        pointer(edge, 1, 30);

        AKNode *top { screen() };    // Dragged to the menu bar: the whole screen
        preview(top, 0, MenuBarH, ScreenW, Full);
        window(top, 48, 10, 54, 36);
        pointer(top, 72, MenuBarH);

        AKNode *alt { screen() };    // Alt held: the half under the pointer
        preview(alt, ScreenW / 2, MenuBarH, ScreenW / 2, Full);
        window(alt, 84, 16, 50, 34);
        pointer(alt, 104, 36);
        keycap(alt, 113, 46);
        break;
    }
    case Margins:
    {
        AKNode *s { screen() };
        window(s, 4, MenuBarH + 4, ScreenW / 2 - 6, Full - 8);
        window(s, ScreenW / 2 + 2, MenuBarH + 4, ScreenW / 2 - 6, Half - 6);
        window(s, ScreenW / 2 + 2, MenuBarH + Half + 2, ScreenW / 2 - 6, Half - 6);
        break;
    }
    case Tabs:
    {
        AKNode *drop { screen() };   // Dropped on the left window's title bar
        window(drop, 0, MenuBarH, ScreenW / 2, Full, Lit);
        window(drop, ScreenW / 2, MenuBarH, ScreenW / 2, Full);
        window(drop, 30, 8, 46, 30);
        pointer(drop, 48, 7);

        arrow();

        AKNode *group { screen() };  // The two as tabs, the bar rising out of the window
        Place(make<AKRoundSolidColor>(GroupBar, CZBorderRadius::MakeTB(3, 0), group), 0, 5, ScreenW / 2 - 1, 8);
        Place(make<AKRoundSolidColor>(Window, CZBorderRadius::MakeTB(2, 0), group), 1, 6, 34, 7);
        window(group, 0, 12, ScreenW / 2, ScreenH - 12, Plain); // Its title bar joins the shown tab
        window(group, ScreenW / 2, MenuBarH, ScreenW / 2, Full);
        break;
    }
    }
}
