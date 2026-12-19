#include <Sidebar/UserRow.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/Core/Events/CZColorSchemeEvent.h>
#include <CZ/Core/Events/CZWindowStateEvent.h>

using namespace CZ;

// Selected while the window isn't activated (like AKSidebarItem's)
static constexpr CZAdaptiveColor InactiveSelection { 0x1F000000, 0x29FFFFFF };

UserRow::UserRow(AKNode *parent) noexcept : AKPressable(CZBorderRadius::Make(6), parent)
{
    layout().setFlexDirection(YGFlexDirectionRow);
    layout().setAlignItems(YGAlignCenter);
    layout().setGap(YGGutterColumn, 8.f);
    layout().setPadding(YGEdgeHorizontal, 4.f);
    layout().setPadding(YGEdgeVertical, 8.f);
    layout().setMargin(YGEdgeBottom, 6.f);
    layout().setFlexShrink(0.f);

    avatar.setPassive();
    texts.setPassive();
    texts.layout().setFlexShrink(1.f);
    name.setPassive();
    detail.setPassive();

    name.setFontSize(13.f);
    name.setFontStyle(SkFontStyle(SkFontStyle::kSemiBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant));
    detail.setFontSize(11.f);

    refresh();
    updateState();
}

void UserRow::refresh() noexcept
{
    const auto picture { AKAvatar::UserPicturePath() };

    if (picture.empty() || !avatar.setPictureFromFile(picture))
        avatar.setPicture(nullptr);

    name.setText(AKAvatar::UserRealName());
    detail.setText(AKAvatar::UserLoginName());
}

void UserRow::setSelected(bool selected) noexcept
{
    if (m_selected == selected)
        return;

    m_selected = selected;
    updateState();
}

void UserRow::updateState() noexcept
{
    const CZColorScheme scheme { colorScheme() };
    const bool emphasized { m_selected && activated() };

    // Like the sections: no hover fill, only the selection's
    if (!m_selected)
        setBackgroundColor(SK_ColorTRANSPARENT);
    else if (emphasized)
        setBackgroundColor(AKTheme::SelectedContentBackground.resolve(scheme));
    else
        setBackgroundColor(InactiveSelection.resolve(scheme));

    name.setTextColor(emphasized ? AKTheme::White : AKTheme::Label);
    detail.setTextColor(emphasized ? CZAdaptiveColor(0xCCFFFFFF, 0xCCFFFFFF) : AKTheme::SecondaryLabel);
}

void UserRow::colorSchemeEvent(const CZColorSchemeEvent &e)
{
    AKPressable::colorSchemeEvent(e);
    updateState();
}

void UserRow::windowStateEvent(const CZWindowStateEvent &e)
{
    AKPressable::windowStateEvent(e);
    updateState();
}
