#ifndef USERACCOUNT_H
#define USERACCOUNT_H

#include <CZ/Core/CZObject.h>
#include <CZ/Core/CZSignal.h>
#include <CZ/Core/CZBusWorker.h>
#include <filesystem>
#include <string>

/**
 * @brief The user running the app: their name, email, picture (the system's account, through
 *        AccountsService) and their phone and address (ours, see Contact).
 *
 * Name, email and picture are the account's, so the login screen and other desktops show them
 * too. Changing them needs no password: AccountsService lets users change their own data (polkit's
 * `org.freedesktop.accounts.change-own-user-data`). Without AccountsService only the picture can
 * be changed, as `~/.face`.
 */
class UserAccount final : public CZ::CZObject
{
public:
    UserAccount() noexcept;

    /// What's saved with Settings, not with the account: `$XDG_CONFIG_HOME/cz-settings/profile.conf`.
    struct Contact
    {
        std::string phone, street, city, region, postalCode, country;

        static Contact Load() noexcept;
        bool save() const noexcept;
        static std::filesystem::path File() noexcept;
    };

    /// AccountsService answered (name and email can be changed).
    bool available() const noexcept { return m_available; }

    const std::string &loginName() const noexcept { return m_login; }
    const std::string &realName() const noexcept { return m_realName; }
    const std::string &email() const noexcept { return m_email; }

    /// The picture's file, empty if there's none.
    const std::filesystem::path &picture() const noexcept { return m_picture; }

    /// Reads the account again (onChanged once it's read).
    void refresh() noexcept;

    void setRealName(const std::string &name) noexcept;
    void setEmail(const std::string &email) noexcept;

    /**
     * @brief Makes @p image (any picture: cropped to a centered square and made 512 pixels wide)
     *        the account's picture. Empty: removes it.
     *
     * @return false if it isn't a picture or it couldn't be saved.
     */
    bool setPicture(const std::filesystem::path &image) noexcept;

    /// Read or changed (also when a change failed: it shows what the account has).
    CZ::CZSignal<> onChanged;

    /// A change failed (e.g. AccountsService refused it).
    CZ::CZSignal<const std::string& /*message*/> onError;

private:
    void call(const char *method, const std::string &value) noexcept;
    std::string m_login, m_realName, m_email;
    std::filesystem::path m_picture;
    bool m_available { false };
    CZ::CZBusWorker m_worker { CZ::CZBusWorker::System };
};

#endif // USERACCOUNT_H
