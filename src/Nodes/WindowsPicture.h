#ifndef WINDOWSPICTURE_H
#define WINDOWSPICTURE_H

#include <CZ/AK/Nodes/AKContainer.h>
#include <memory>
#include <vector>

/**
 * @brief What a group of the Desktop & Dock pane does, drawn on small screens (150 x 63, the shape
 *        of a wide monitor): shown at the top of its card, above the rows.
 *
 * - Snapping: one screen per row, in their order (an edge, the menu bar, Alt).
 * - Margins: three tiled windows with margins.
 * - Tabs: a window dropped on another's title bar, then the two as tabs.
 */
class WindowsPicture final : public CZ::AKContainer
{
public:
    enum Kind { Snapping, Margins, Tabs };
    WindowsPicture(Kind kind, CZ::AKNode *parent = nullptr) noexcept;

private:
    CZ::AKNode *screen() noexcept;
    enum Bar { Normal, Lit, Plain };
    void window(CZ::AKNode *screen, int x, int y, int w, int h, Bar bar = Normal) noexcept;
    void preview(CZ::AKNode *screen, int x, int y, int w, int h) noexcept;
    void pointer(CZ::AKNode *screen, int x, int y) noexcept;
    void keycap(CZ::AKNode *screen, int x, int y) noexcept;
    void arrow() noexcept;
    template <class T, class... Args> T *make(Args&&... args) noexcept;

    CZ::AKContainer m_row;
    std::vector<std::unique_ptr<CZ::AKNode>> m_nodes;
};

#endif // WINDOWSPICTURE_H
