#ifndef USERPANE_H
#define USERPANE_H

#include <Panes/Pane.h>
#include <Backend/UserAccount.h>
#include <CZ/Marco/MFileChooser.h>
#include <CZ/Marco/Roles/MDialog.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKFormRow.h>
#include <CZ/AK/Nodes/AKPressable.h>
#include <CZ/AK/Nodes/AKAvatar.h>
#include <CZ/AK/Nodes/AKRoundSolidColor.h>
#include <CZ/AK/Nodes/AKTextInput.h>
#include <CZ/AK/Nodes/AKText.h>
#include <CZ/Core/CZTimer.h>
#include <memory>

namespace CZ { class MToplevel; }

/**
 * @brief The user's account, opened from the top of the sidebar (like macOS's Apple ID pane).
 *
 * [picture (click: Change Picture…), name, email]
 * [Name, Email, Phone]
 * [Address: street, city, state, postal code, country]
 * [Account Name (the login name, read only)]
 *
 * Name, email and picture are the system account's (see UserAccount), phone and address are kept
 * by Settings. Fields are saved a moment after they're edited, or on Enter.
 */
class UserPane final : public Pane
{
public:
    UserPane() noexcept;
    ~UserPane() noexcept;

    /// The account's name or picture changed (the sidebar shows them).
    CZ::CZSignal<> onChanged;

    void paneShown() noexcept override;

protected:
    void colorSchemeEvent(const CZ::CZColorSchemeEvent &e) override;

private:
    // A form row with a text field at the right
    struct Field
    {
        Field(const std::string &title, const std::string &placeholder, CZ::AKNode *parent) noexcept;
        CZ::AKFormRow row;
        CZ::AKTextInput input;
    };

    // The picture, clickable
    struct Picture final : public CZ::AKPressable
    {
        Picture(CZ::AKNode *parent) noexcept;
        CZ::AKAvatar avatar { 84, this };
        CZ::AKRoundSolidColor editPill { 0x99000000, CZ::CZBorderRadius::Make(8), this };
        CZ::AKText edit { "Edit", &editPill };
    protected:
        void updateState() noexcept override;
    };

    void load() noexcept;
    void updateHeader() noexcept;
    void updateColors() noexcept;
    void saveAccount(bool submitted) noexcept; // Enter: tells what's wrong
    void saveContact() noexcept;
    void choosePicture() noexcept;
    void setPicture(const std::filesystem::path &path) noexcept;
    void showError(const std::string &title, const std::string &message) noexcept;
    void openDialog(std::unique_ptr<CZ::MDialog> dialog) noexcept;
    CZ::MToplevel *window() const noexcept;

    UserAccount m_account;
    UserAccount::Contact m_contact;

    CZ::AKContainer header { YGFlexDirectionColumn, false, this };
    Picture picture { &header };
    CZ::AKText name { "", &header };
    CZ::AKText email { "", &header };

    CZ::AKFormSection personal { "", this };
    Field nameField { "Name", "Full Name", &personal.card };
    Field emailField { "Email", "name@example.com", &personal.card };
    Field phoneField { "Phone", "Phone Number", &personal.card };

    CZ::AKFormSection address { "Address", this };
    Field streetField { "Street", "Street and Number", &address.card };
    Field cityField { "City", "City", &address.card };
    Field regionField { "State/Province", "State or Province", &address.card };
    Field postalField { "Postal Code", "Postal Code", &address.card };
    Field countryField { "Country/Region", "Country or Region", &address.card };

    CZ::AKFormSection account { "", this };
    CZ::AKFormRow loginRow { "Account Name", &account.card };
    CZ::AKText login { "", &loginRow.trailing };

    CZ::AKText note { "", this };

    CZ::CZTimer m_accountTimer, m_contactTimer; // Saving a moment after the last edit
    CZ::MFileChooser m_chooser;
    std::unique_ptr<CZ::MDialog> m_dialog;
    bool m_loading { false };
};

#endif // USERPANE_H
