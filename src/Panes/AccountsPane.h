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
#include <CZ/Marco/MFileChooser.h>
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
    std::unique_ptr<CZ::AKIconTile> icon; ///< By the kind of account
    CZ::AKFontIcon chevron { "chevron_right", 18, &trailing };


private:
    AccountsPane &m_pane;
    CZ::SVAccount::Type m_type {};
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
 * CalDAV accounts (Calendar, Reminders, Contacts) and mail ones (Mail: IMAP or POP, and SMTP).
 * They're added with their servers (or an email address to find them from) and password, checked
 * by signing in.
 *
 * They can be exported to a file and imported from it (see SVAccountProfile), without passwords:
 * importing asks for them, showing the servers first.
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
    CZ::AKButton importButton { "Import…", &buttons };
    CZ::AKButton exportButton { "Export…", &buttons };
    CZ::AKButton addButton { "Add Account…", &buttons };

    CZ::AKFormSection apps { "Apps Allowed to Use Your Accounts", this };

private:
    friend class AppAccessRow;
    void update() noexcept;
    void chooseType() noexcept;
    void addCalDAV() noexcept;
    void addMail() noexcept;
    void confirmDelete(const CZ::SVAccount &account) noexcept;
    void openDialog(std::unique_ptr<CZ::MDialog> dialog) noexcept;
    CZ::MToplevel *window() const noexcept;

    /// A dialog telling something.
    void tell(const std::string &title, const std::string &text) noexcept;

    /// A dialog to choose some of @p list. The ones in @p unavailable are shown, but can't be chosen.
    void chooseAccounts(const std::string &title, const std::string &text, const std::string &accept, const std::vector<CZ::SVAccount> &list,
                        const std::vector<bool> &unavailable, std::function<void(const std::vector<CZ::SVAccount> &chosen)> done) noexcept;
    void exportAccounts(const std::vector<CZ::SVAccount> &list) noexcept;
    void importFile(const std::filesystem::path &path) noexcept;

    /// Asks for the password of the next account being imported (see m_imports), and adds it.
    void importNext() noexcept;

    std::vector<std::unique_ptr<AccountRow>> m_rows;
    std::vector<std::unique_ptr<AppAccessRow>> m_appRows;
    std::unique_ptr<CZ::MDialog> m_dialog;
    CZ::MFileChooser m_chooser;
    std::vector<CZ::SVAccount> m_imports; // The ones left to sign in to
    size_t m_importCount { 0 };

    // The controls of the dialog that adds an account (while it's open)
    struct SignIn
    {
        CZ::MPopUpButton *type {};
        CZ::AKTextInput *email {}, *username {}, *password {}, *server {};

        // Mail
        CZ::AKTextInput *fullName {}, *outgoing {}, *serverPort {}, *outgoingPort {};
        CZ::AKContainer *serverRow {}, *outgoingRow {};
        CZ::AKContainer *status {};
        CZ::AKActivityIndicator *spinner {};
        CZ::AKText *statusText {};
        CZ::AKButton *signIn {};
        bool busy { false };
    };
    void addStatus(CZ::MDialog &dialog, SignIn &signIn) noexcept;
    void showStatus(bool busy, const std::string &text, bool error) noexcept;
    void saveAccount(CZ::MDialog &dialog, const CZ::SVAccount &account, const std::string &password) noexcept;
    std::unique_ptr<SignIn> m_signIn;
    CZ::UInt64 m_signInSerial { 0 }; // Results of a dialog that's gone are ignored
};

#endif // ACCOUNTSPANE_H
