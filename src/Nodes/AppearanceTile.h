#ifndef APPEARANCETILE_H
#define APPEARANCETILE_H

#include <CZ/AK/Nodes/AKCanvas.h>
#include <functional>

/**
 * @brief One of the Appearance pane's choices, drawn as a small desktop with a window: Light, Dark
 *        or Auto (half of each), with the accent ring when selected, like macOS's.
 */
class AppearanceTile final : public CZ::AKCanvas
{
public:
    enum class Kind { Light, Dark, Auto };

    static constexpr SkSize Size { 68.f, 46.f };
    static constexpr SkScalar RingRoom { 4.f };

    AppearanceTile(Kind kind, CZ::AKNode *parent = nullptr) noexcept;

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
    Kind m_kind;
    bool m_selected { false }, m_pressed { false };
};

#endif // APPEARANCETILE_H
