#ifndef ACCOUNTSPANE_H
#define ACCOUNTSPANE_H

#include <Panes/Pane.h>
#include <CZ/Services/SVAccounts.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKFormRow.h>
#include <CZ/AK/Nodes/AKIconTile.h>
#include <CZ/AK/Nodes/AKFontIcon.h>
#include <CZ/AK/Nodes/AKSwitch.h>
#include <CZ/AK/Nodes/AKButton.h>
#include <CZ/AK/Nodes/AKTextInput.h>
#include <CZ/AK/Nodes/AKActivityIndicator.h>
#include <CZ/Marco/Roles/MDialog.h>
#include <CZ/Marco/Nodes/MPopUpButton.h>
#include <memory>
#include <vector>

class AccountsPane;

/// An account of the list: its icon, description and what it's used for.
class AccountRow final : public CZ::AKFormRow
{
public:
    AccountRow(AccountsPane &pane, CZ::AKNode *parent) noexcept;
    void set(const CZ::SVAccount &account) noexcept;

    std::string accountId;
    CZ::AKIconTile icon { "calendar_month", CZ::AKTheme::SystemRed, 26, &leading };
    CZ::AKFontIcon chevron { "chevron_right", 18, &trailing };

protected:
    void colorSchemeEvent(const CZ::CZColorSchemeEvent &e) override;

private:
    AccountsPane &m_pane;
};

/// An app that asked for the accounts: allowed or not.
class AppAccessRow final : public CZ::AKFormRow
{
public:
    AppAccessRow(AccountsPane &pane, CZ::AKNode *parent) noexcept;
    void set(const std::string &appId, bool allowed) noexcept;

    std::string appId;
    CZ::AKSwitch allowed { false, &trailing };

private:
    AccountsPane &m_pane;
};

/**
 * @brief Internet Accounts: the accounts apps use (like macOS's), and which apps may use them.
 *
 * Only CalDAV accounts for now (used by Calendar): added with their server (or an email address
 * to find it from) and password, checked by signing in. Their other uses (Reminders, Contacts)
 * are saved for the apps that will use them.
 *
 * Stored by SVAccounts (shared with the apps).
 */
class AccountsPane final : public Pane
{
public:
    AccountsPane() noexcept;

    /// The account's settings (what it's used for, its description) and deleting it.
    void showAccount(const std::string &accountId) noexcept;

    std::shared_ptr<CZ::SVAccounts> accounts { CZ::SVAccounts::GetOrMake() };

    CZ::AKFormSection list { "", this };
    CZ::AKFormRow emptyRow { "No accounts", &list.card };
    CZ::AKContainer buttons { YGFlexDirectionRow, false, this };
    CZ::AKButton addButton { "Add Account…", &buttons };

    CZ::AKFormSection apps { "Apps Allowed to Use Your Accounts", this };

private:
    friend class AppAccessRow;
    void update() noexcept;
    void chooseType() noexcept;
    void addCalDAV() noexcept;
    void confirmDelete(const CZ::SVAccount &account) noexcept;
    void openDialog(std::unique_ptr<CZ::MDialog> dialog) noexcept;
    static void FitDialog(CZ::MDialog &dialog) noexcept;

    std::vector<std::unique_ptr<AccountRow>> m_rows;
    std::vector<std::unique_ptr<AppAccessRow>> m_appRows;
    std::unique_ptr<CZ::MDialog> m_dialog;

    // The CalDAV dialog's controls (while it's open)
    struct SignIn
    {
        CZ::MPopUpButton *type {};
        CZ::AKTextInput *email {}, *username {}, *password {}, *server {};
        CZ::AKContainer *status {};
        CZ::AKActivityIndicator *spinner {};
        CZ::AKText *statusText {};
        CZ::AKButton *signIn {};
        bool busy { false };
    };
    std::unique_ptr<SignIn> m_signIn;
    CZ::UInt64 m_signInSerial { 0 }; // Results of a dialog that's gone are ignored
};

#endif // ACCOUNTSPANE_H
