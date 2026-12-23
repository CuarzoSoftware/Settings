#ifndef WINDOWSPICTURE_H
#define WINDOWSPICTURE_H

#include <CZ/AK/Nodes/AKCanvas.h>

/**
 * @brief What a group of the Desktop & Dock pane does, drawn on small desktops (in the style of the
 *        Appearance pane's, see AppearanceTile): shown at the top of its card, above the rows.
 *
 * - Snapping: one desktop per row, in their order (an edge, the menu bar, Alt).
 * - Margins: snapped windows without and with margins.
 * - Tabs: a window dropped on another's title bar, then the two as tabs.
 *
 * As wide as its card, the desktops in the middle (smaller if they don't fit).
 */
class WindowsPicture final : public CZ::AKCanvas
{
public:
    enum Kind { Snapping, Margins, Tabs };

    static constexpr SkScalar DesktopW { 136.f }, DesktopH { 84.f }; ///< Each desktop
    static constexpr SkScalar Margin { 14.f }; ///< Above and below them

    WindowsPicture(Kind kind, CZ::AKNode *parent = nullptr) noexcept;

protected:
    void draw(SkCanvas &canvas, const SkSize &size) override;

private:
    Kind m_kind;
};

#endif // WINDOWSPICTURE_H
