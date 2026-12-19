#ifndef USERROW_H
#define USERROW_H

#include <CZ/AK/Nodes/AKPressable.h>
#include <CZ/AK/Nodes/AKContainer.h>
#include <CZ/AK/Nodes/AKAvatar.h>
#include <CZ/AK/Nodes/AKText.h>

/**
 * @brief The user running the app at the top of the sidebar: their picture, full name and login
 *        name. Clicking it shows their account (the "user" pane), selected like a section.
 */
class UserRow final : public CZ::AKPressable
{
public:
    UserRow(CZ::AKNode *parent) noexcept;

    static constexpr CZ::Int32 AvatarSize { 36 };

    /// Reads the user's name and picture again.
    void refresh() noexcept;

    /// Highlighted like the sidebar's selected section.
    void setSelected(bool selected) noexcept;
    bool selected() const noexcept { return m_selected; }

    CZ::AKAvatar avatar { AvatarSize, this };
    CZ::AKContainer texts { YGFlexDirectionColumn, false, this };
    CZ::AKText name { "", &texts };
    CZ::AKText detail { "", &texts };

protected:
    void updateState() noexcept override;
    void colorSchemeEvent(const CZ::CZColorSchemeEvent &e) override;
    void windowStateEvent(const CZ::CZWindowStateEvent &e) override;

private:
    bool m_selected { false };
};

#endif // USERROW_H
