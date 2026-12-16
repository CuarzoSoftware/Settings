#include <Panes/AccountsPane.h>
#include <Backend/AppNames.h>
#include <CZ/AK/AKScene.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/AK/Nodes/AKAvatar.h>
#include <CZ/Core/CZTimer.h>
#include <CZ/Core/Events/CZColorSchemeEvent.h>
#include <CZ/Marco/Roles/MToplevel.h>
#include <algorithm>
#include <cstdlib>

using namespace CZ;

static constexpr SkScalar DialogWidth { 480.f };
static constexpr SkScalar FieldWidth { 260.f };

/// The usual ports, encrypted.
static constexpr const char *PortIMAP { "993" }, *PortPOP { "995" }, *PortSMTP { "465" };

/// 1 to 65535, or empty (the usual one).
static bool ValidPort(const std::string &port) noexcept
{
    const int n { port.empty() ? 1 : std::atoi(port.c_str()) };
    return n > 0 && n < 65536;
}

/// What SVMail takes. With the usual port, only the host: if it doesn't answer there, others are tried too.
static std::string ServerAddress(const std::string &host, const std::string &port, const char *usual) noexcept
{
    return host.empty() || port.empty() || port == usual || host.find(':') != std::string::npos ? host : host + ":" + port;
}

/// "Calendars, Contacts", or "Inactive".
static std::string ServicesSummary(const SVAccount &a) noexcept
{
    std::string s;

    for (const auto &[service, name] : { std::pair{ SVAccount::Calendars, "Calendars" },
                                         std::pair{ SVAccount::Reminders, "Reminders" },
                                         std::pair{ SVAccount::Contacts, "Contacts" },
                                         std::pair{ SVAccount::Mail, "Mail" } })
        if (a.uses(service))
            s += (s.empty() ? "" : ", ") + std::string(name);

    return s.empty() ? "Inactive" : s;
}

static const char *IconOf(const SVAccount &a) noexcept
{
    return a.type == SVAccount::Type::Mail ? "mail" : "calendar_month";
}

static CZAdaptiveColor ColorOf(const SVAccount &a) noexcept
{
    return a.type == SVAccount::Type::Mail ? AKTheme::SystemBlue : AKTheme::SystemRed;
}

/// The host of @p url ("https://dav.example.com/x" → "dav.example.com").
static std::string Host(const std::string &url) noexcept
{
    auto start { url.find("://") };
    start = start == std::string::npos ? 0 : start + 3;
    const auto end { url.find_first_of(":/", start) };
    return url.substr(start, end == std::string::npos ? std::string::npos : end - start);
}

/* ---------------------------------------- AccountRow ---------------------------------------- */

AccountRow::AccountRow(AccountsPane &pane, AKNode *parent) noexcept : AKFormRow("", parent), m_pane(pane)
{
    const SkRegion empty;
    chevron.setInputRegion(&empty);
    chevron.setColor(AKTheme::SecondaryLabel.resolve(colorScheme()));

    setClickable(true);
    onClicked.subscribe(this, [this](const auto &){ m_pane.showAccount(accountId); });
}

void AccountRow::set(const SVAccount &account) noexcept
{
    accountId = account.id;

    if (!icon || m_type != account.type)
    {
        const SkRegion empty;
        m_type = account.type;
        icon = std::make_unique<AKIconTile>(IconOf(account), ColorOf(account), 26, &leading);
        icon->setInputRegion(&empty);
    }

    title.setText(account.description);
    setSubtitle(ServicesSummary(account));
}

void AccountRow::colorSchemeEvent(const CZColorSchemeEvent &e)
{
    AKFormRow::colorSchemeEvent(e);
    chevron.setColor(AKTheme::SecondaryLabel.resolve(colorScheme()));
}

/* --------------------------------------- AppAccessRow --------------------------------------- */

AppAccessRow::AppAccessRow(AccountsPane &pane, AKNode *parent) noexcept : AKFormRow("", parent), m_pane(pane)
{
    allowed.onToggled.subscribe(this, [this](bool on){
        m_pane.accounts->setAccess(appId, on ? SVAccounts::Access::Allowed : SVAccounts::Access::Denied);
    });
}

void AppAccessRow::set(const std::string &id, bool isAllowed) noexcept
{
    if (appId != id)
    {
        appId = id;
        const std::string name { AppName(id) };
        title.setText(name);
        setSubtitle(name == id ? "" : id);
    }

    if (allowed.on() != isAllowed)
        allowed.setOn(isAllowed, false);
}

/* --------------------------------------- AccountsPane --------------------------------------- */

AccountsPane::AccountsPane() noexcept : Pane("accounts", "Internet Accounts")
{
    emptyRow.title.setTextColor(AKTheme::SecondaryLabel);

    buttons.layout().setJustifyContent(YGJustifyFlexEnd);
    buttons.layout().setMargin(YGEdgeTop, -10.f);

    // A plain button (not the accent color), like macOS's
    addButton.setBackgroundColor(AKTheme::ControlColor);
    addButton.setContentColor(AKTheme::ControlText);
    addButton.onClick.subscribe(this, [this](const auto &){ chooseType(); });

    accounts->onChanged.subscribe(this, [this]{ update(); });
    update();
}

void AccountsPane::update() noexcept
{
    const auto &list_ { accounts->accounts() };

    // Reused in place
    while (m_rows.size() > list_.size())
        m_rows.pop_back();

    while (m_rows.size() < list_.size())
        m_rows.emplace_back(std::make_unique<AccountRow>(*this, &list.card));

    for (size_t i = 0; i < list_.size(); i++)
        m_rows[i]->set(list_[i]);

    emptyRow.setVisible(list_.empty());
    list.updateSeparators();

    // The apps that asked (System Settings itself isn't listed)
    const auto &access { accounts->accessList() };

    while (m_appRows.size() > access.size())
        m_appRows.pop_back();

    while (m_appRows.size() < access.size())
        m_appRows.emplace_back(std::make_unique<AppAccessRow>(*this, &apps.card));

    for (size_t i = 0; i < access.size(); i++)
        m_appRows[i]->set(access[i].first, access[i].second == SVAccounts::Access::Allowed);

    apps.setVisible(!access.empty());
    apps.updateSeparators();
}

void AccountsPane::chooseType() noexcept
{
    auto dialog { std::make_unique<MDialog>("Add an Account", "Choose the kind of account to add.") };
    dialog->setIcon("alternate_email", AKTheme::SystemBlue);
    dialog->layout().setWidth(DialogWidth);

    MDialog &d { *dialog };
    auto &section { d.own(std::make_unique<AKFormSection>("", &d.content)) };

    auto &caldav { d.own(std::make_unique<AKFormRow>("CalDAV Account", &section.card)) };
    caldav.setSubtitle("Calendars, reminders and contacts on iCloud, Fastmail, Nextcloud and other servers");
    d.own(std::make_unique<AKIconTile>("calendar_month", AKTheme::SystemRed, 26, &caldav.leading));
    caldav.setClickable(true);
    caldav.onClicked.subscribe(&d, [this, &d](const auto &){
        d.close();
        // Not from the dialog's own event
        CZTimer::OneShot(0, [this](CZTimer*){ addCalDAV(); });
    });

    auto &mail { d.own(std::make_unique<AKFormRow>("Mail Account", &section.card)) };
    mail.setSubtitle("Email from any provider, with IMAP or POP");
    d.own(std::make_unique<AKIconTile>("mail", AKTheme::SystemBlue, 26, &mail.leading));
    mail.setClickable(true);
    mail.onClicked.subscribe(&d, [this, &d](const auto &){
        d.close();
        CZTimer::OneShot(0, [this](CZTimer*){ addMail(); });
    });

    // Google's CalDAV requires signing in with Google (OAuth)
    auto &google { d.own(std::make_unique<AKFormRow>("Google", &section.card)) };
    google.setSubtitle("Calendar and Contacts are coming soon. For Gmail, add a Mail Account");
    google.title.setTextColor(AKTheme::SecondaryLabel);
    d.own(std::make_unique<AKIconTile>("mail", AKTheme::SystemGray, 26, &google.leading)).setOpacity(0.5f);

    section.updateSeparators();
    dialog->addButton("Cancel", MDialog::Role::Cancel);
    openDialog(std::move(dialog));
}

/* -------------------------------------- Adding accounts -------------------------------------- */

void AccountsPane::addStatus(MDialog &d, SignIn &signIn) noexcept
{
    SignIn *s { &signIn };

    // Signing in…, or why it failed
    s->status = &d.own(std::make_unique<AKContainer>(YGFlexDirectionRow, false, &d.content));
    s->status->layout().setGap(YGGutterColumn, 6.f);
    s->status->layout().setAlignItems(YGAlignCenter);
    s->spinner = &d.own(std::make_unique<AKActivityIndicator>(14, s->status));
    s->statusText = &d.own(std::make_unique<AKText>("", s->status));
    s->statusText->setFontSize(11.f);
    s->statusText->setWraps(true);
    // The width left next to the spinner (not its unwrapped width, which would widen the dialog)
    s->statusText->layout().setFlexGrow(1.f);
    s->statusText->layout().setFlexShrink(1.f);
    s->statusText->layout().setFlexBasis(0.f);
    s->status->setVisible(false);
}

void AccountsPane::showStatus(MDialog &d, bool busy, const std::string &text, bool error) noexcept
{
    SignIn *s { m_signIn.get() };

    if (!s)
        return;

    s->busy = busy;
    s->status->setVisible(true);
    s->spinner->setVisible(busy);
    busy ? s->spinner->start() : s->spinner->stop();
    s->statusText->setText(text);
    s->statusText->setTextColor(error ? AKTheme::SystemRed : AKTheme::SecondaryLabel);
    s->signIn->setEnabled(!busy);
    FitDialog(d);
}

void AccountsPane::saveAccount(MDialog &d, const SVAccount &account, const std::string &password) noexcept
{
    showStatus(d, true, "Saving…", false);

    accounts->add(account, password, [this, &d, serial = m_signInSerial](bool ok, const std::string &error){
        if (serial != m_signInSerial || !m_signIn)
            return;

        if (!ok)
            return showStatus(d, false, error, true);

        m_signIn.reset();
        m_signInSerial++;

        if (m_dialog)
            m_dialog->close();
    });
}

void AccountsPane::addCalDAV() noexcept
{
    auto dialog { std::make_unique<MDialog>("Add a CalDAV Account",
        "Automatic finds the server from your email address. Your password is kept in the keyring.") };
    dialog->setIcon("calendar_month", AKTheme::SystemRed);
    dialog->layout().setWidth(DialogWidth);

    MDialog &d { *dialog };
    auto s { std::make_unique<SignIn>() };

    auto &section { d.own(std::make_unique<AKFormSection>("", &d.content)) };
    auto &typeRow { d.own(std::make_unique<AKFormRow>("Account Type", &section.card)) };
    s->type = &d.own(std::make_unique<MPopUpButton>(std::vector<std::string>{ "Automatic", "Manual" }, &typeRow.trailing));

    s->email = &d.own(std::make_unique<AKTextInput>("Email Address", &d.content));
    s->username = &d.own(std::make_unique<AKTextInput>("User Name", &d.content));
    s->password = &d.own(std::make_unique<AKTextInput>("Password", &d.content));
    s->password->setPasswordMode(true);
    s->password->setShowsVisibilityToggle(true);
    s->server = &d.own(std::make_unique<AKTextInput>("Server Address, e.g. dav.example.com", &d.content));

    addStatus(d, *s);

    const auto valid = [this]{
        const SignIn *s { m_signIn.get() };

        if (!s || s->password->text().empty())
            return false;

        if (s->type->selectedIndex() == 1)
            return !s->username->text().empty() && !s->server->text().empty();

        return s->email->text().find('@') != std::string::npos;
    };

    const auto refresh = [this, valid]{
        if (SignIn *s { m_signIn.get() })
            s->signIn->setEnabled(!s->busy && valid());
    };

    const auto applyType = [this, refresh, &d]{
        SignIn *s { m_signIn.get() };

        if (!s)
            return;

        const bool manual { s->type->selectedIndex() == 1 };

        // Manual: what Automatic typed carries over
        if (manual && s->username->text().empty())
            s->username->setText(s->email->text());

        s->email->setVisible(!manual);
        s->username->setVisible(manual);
        s->server->setVisible(manual);
        s->status->setVisible(false);
        refresh();
        FitDialog(d);
    };

    d.addButton("Cancel", MDialog::Role::Cancel, [this]{
        m_signIn.reset();
        m_signInSerial++;
        return true;
    });

    s->signIn = &d.addButton("Sign In", MDialog::Role::Default, [this, valid, &d]{
        SignIn *s { m_signIn.get() };

        if (!s || s->busy || !valid())
            return false;

        const bool manual { s->type->selectedIndex() == 1 };
        const std::string address { manual ? s->server->text() : s->email->text() };
        const std::string username { manual ? s->username->text() : s->email->text() };
        const std::string password { s->password->text() };
        const UInt64 serial { m_signInSerial };

        showStatus(d, true, "Signing in…", false);

        accounts->discoverCalDAV(address, username, password,
            [this, &d, serial, manual, address, username, password](const SVCalDAVDiscovery &found){
            // The dialog was closed meanwhile
            if (serial != m_signInSerial || !m_signIn)
                return;

            if (!found.ok())
                return showStatus(d, false, found.message, true);

            for (const auto &a : accounts->accounts())
                if (a.server == found.server && a.username == username)
                    return showStatus(d, false, "This account was already added.", true);

            SVAccount account;
            account.type = SVAccount::Type::CalDAV;
            account.server = found.server;
            account.username = username;
            account.principal = found.principal;
            account.calendarHome = found.calendarHome;
            account.addressBookHome = found.addressBookHome;
            account.services = SVAccount::Calendars;

            for (const SVCalDAVCalendar &c : found.calendars)
                if (c.todos)
                    account.services |= SVAccount::Reminders;

            if (!found.addressBookHome.empty())
                account.services |= SVAccount::Contacts;

            account.description = manual ? Host(found.server) : address;

            saveAccount(d, account, password);
        });

        return false;
    });

    s->type->onSelected.subscribe(&d, [applyType](size_t){ applyType(); });

    for (AKTextInput *input : { s->email, s->username, s->password, s->server })
    {
        input->onTextChanged.subscribe(&d, [refresh](const std::string &){ refresh(); });
        input->onSubmit.subscribe(&d, [&d](const std::string &){ d.accept(); });
        input->onCancel.subscribe(&d, [&d]{ d.reject(); });
    }

    // Typing right away
    d.onMappedChanged.subscribe(&d, [this, &d]{
        if (d.mapped() && m_signIn)
            (m_signIn->type->selectedIndex() == 1 ? m_signIn->username : m_signIn->email)->focus();
    });

    // Automatic: mapped with the size of its fields (and nothing typed yet)
    s->username->setVisible(false);
    s->server->setVisible(false);
    s->signIn->setEnabled(false);

    openDialog(std::move(dialog));
    m_signIn = std::move(s);
}

void AccountsPane::addMail() noexcept
{
    auto dialog { std::make_unique<MDialog>("Add a Mail Account",
        "Automatic finds the servers from your email address. Your password is kept in the keyring.") };
    dialog->setIcon("mail", AKTheme::SystemBlue);
    dialog->layout().setWidth(DialogWidth);

    MDialog &d { *dialog };
    auto s { std::make_unique<SignIn>() };

    auto &section { d.own(std::make_unique<AKFormSection>("", &d.content)) };
    auto &typeRow { d.own(std::make_unique<AKFormRow>("Account Type", &section.card)) };
    s->type = &d.own(std::make_unique<MPopUpButton>(std::vector<std::string>{ "Automatic", "IMAP", "POP" }, &typeRow.trailing));

    s->fullName = &d.own(std::make_unique<AKTextInput>("Full Name", &d.content));
    s->fullName->setText(AKAvatar::UserRealName());
    s->email = &d.own(std::make_unique<AKTextInput>("Email Address", &d.content));
    s->username = &d.own(std::make_unique<AKTextInput>("User Name (optional)", &d.content));
    s->password = &d.own(std::make_unique<AKTextInput>("Password", &d.content));
    s->password->setPasswordMode(true);
    s->password->setShowsVisibilityToggle(true);

    // "imap.example.com", "Port" "993"
    const auto server { [&d](const char *title, const char *usual, AKContainer *&row, AKTextInput *&host, AKTextInput *&port){
        row = &d.own(std::make_unique<AKContainer>(YGFlexDirectionRow, false, &d.content));
        row->layout().setAlignItems(YGAlignCenter);
        row->layout().setGap(YGGutterColumn, 8.f);
        host = &d.own(std::make_unique<AKTextInput>(title, row));
        host->layout().setFlex(1.f);
        d.own(std::make_unique<AKText>("Port", row)).setFontSize(13.f);
        port = &d.own(std::make_unique<AKTextInput>(usual, row));
        port->setText(usual);
        port->layout().setWidth(64.f);
        port->onTextChanged.subscribe(&d, [port](const std::string &text){
            std::string digits { text };
            std::erase_if(digits, [](char c){ return c < '0' || c > '9'; });

            if (digits != text)
                port->setText(digits);
        });
    } };
    server("Incoming Mail Server", PortIMAP, s->serverRow, s->server, s->serverPort);
    server("Outgoing Mail Server", PortSMTP, s->outgoingRow, s->outgoing, s->outgoingPort);
    addStatus(d, *s);

    const auto valid = [this]{
        const SignIn *s { m_signIn.get() };

        if (!s || s->password->text().empty() || s->email->text().find('@') == std::string::npos)
            return false;

        if (s->type->selectedIndex() == 0)
            return true;

        // Another port is of a server: it has to be known which
        const auto ok { [](const AKTextInput *host, const std::string &port, const std::string &usual){
            return ValidPort(port) && (!host->text().empty() || port.empty() || port == usual); } };
        return ok(s->server, s->serverPort->text(), s->type->selectedIndex() == 2 ? PortPOP : PortIMAP) && ok(s->outgoing, s->outgoingPort->text(), PortSMTP);
    };

    const auto refresh = [this, valid]{
        if (SignIn *s { m_signIn.get() })
            s->signIn->setEnabled(!s->busy && valid());
    };

    d.addButton("Cancel", MDialog::Role::Cancel, [this]{
        m_signIn.reset();
        m_signInSerial++;
        return true;
    });

    s->signIn = &d.addButton("Sign In", MDialog::Role::Default, [this, valid, &d]{
        SignIn *s { m_signIn.get() };

        if (!s || s->busy || !valid())
            return false;

        const bool manual { s->type->selectedIndex() > 0 };
        SVMail::Request request;
        request.email = s->email->text();
        request.password = s->password->text();
        request.protocol = s->type->selectedIndex() == 2 ? SVMailSettings::Protocol::POP : SVMailSettings::Protocol::IMAP;

        // The ones left empty are looked for too
        if (manual)
        {
            request.username = s->username->text();
            request.incoming = ServerAddress(s->server->text(), s->serverPort->text(), request.protocol == SVMailSettings::Protocol::POP ? PortPOP : PortIMAP);
            request.outgoing = ServerAddress(s->outgoing->text(), s->outgoingPort->text(), PortSMTP);
        }

        showStatus(d, true, manual && !request.incoming.empty() && !request.outgoing.empty() ? "Signing in…" : "Looking for the servers and signing in…", false);

        accounts->discoverMail(request, [this, &d, serial = m_signInSerial, request, fullName = s->fullName->text()](const SVMailDiscovery &found){
            if (serial != m_signInSerial || !m_signIn)
                return;

            if (!found.ok())
                return showStatus(d, false, (found.outgoingFailed ? "Mail can be received, but not sent. " : "") + found.error.message, true);

            for (const auto &a : accounts->accounts())
                if (a.type == SVAccount::Type::Mail && a.mail.incoming.host == found.settings.incoming.host &&
                    a.mail.incoming.username == found.settings.incoming.username && a.mail.protocol == found.settings.protocol)
                    return showStatus(d, false, "This account was already added.", true);

            SVAccount account;
            account.type = SVAccount::Type::Mail;
            account.email = request.email;
            account.fullName = fullName;
            account.server = found.settings.incoming.host;
            account.username = found.settings.incoming.username;
            account.mail = found.settings;
            account.services = SVAccount::Mail;
            account.description = request.email;
            saveAccount(d, account, request.password);
        });

        return false;
    });

    s->type->onSelected.subscribe(&d, [this, refresh, &d](size_t index){
        if (SignIn *s { m_signIn.get() })
        {
            s->username->setVisible(index > 0);
            s->serverRow->setVisible(index > 0);
            s->outgoingRow->setVisible(index > 0);

            // Unless another one was typed
            const char *usual { index == 2 ? PortPOP : PortIMAP };
            s->serverPort->setPlaceholder(usual);

            if (const std::string &port { s->serverPort->text() }; port.empty() || port == PortIMAP || port == PortPOP)
                s->serverPort->setText(usual);

            s->status->setVisible(false);
            refresh();
            FitDialog(d);
        }
    });

    for (AKTextInput *input : { s->fullName, s->email, s->username, s->password, s->server, s->serverPort, s->outgoing, s->outgoingPort })
    {
        input->onTextChanged.subscribe(&d, [refresh](const std::string &){ refresh(); });
        input->onSubmit.subscribe(&d, [&d](const std::string &){ d.accept(); });
        input->onCancel.subscribe(&d, [&d]{ d.reject(); });
    }

    d.onMappedChanged.subscribe(&d, [this, &d]{
        if (d.mapped() && m_signIn)
            (m_signIn->fullName->text().empty() ? m_signIn->fullName : m_signIn->email)->focus();
    });

    s->username->setVisible(false);
    s->serverRow->setVisible(false);
    s->outgoingRow->setVisible(false);

    s->signIn->setEnabled(false);
    openDialog(std::move(dialog));
    m_signIn = std::move(s);
}

void AccountsPane::showAccount(const std::string &accountId) noexcept
{
    const SVAccount *found { accounts->find(accountId) };

    if (!found)
        return;

    const SVAccount account { *found };
    auto dialog { std::make_unique<MDialog>(account.description, account.typeName() + " · " + account.username) };
    dialog->setIcon(IconOf(account), ColorOf(account));
    dialog->layout().setWidth(DialogWidth);

    MDialog &d { *dialog };

    // What it's used for: applied right away
    auto &uses { d.own(std::make_unique<AKFormSection>("Use This Account For", &d.content)) };

    for (const auto &[service, name, icon, color] : {
            std::tuple{ SVAccount::Calendars, "Calendars", "calendar_month", AKTheme::SystemRed },
            std::tuple{ SVAccount::Reminders, "Reminders", "checklist", AKTheme::SystemOrange },
            std::tuple{ SVAccount::Contacts, "Contacts", "contacts", AKTheme::SystemBrown },
            std::tuple{ SVAccount::Mail, "Mail", "mail", AKTheme::SystemBlue } })
    {
        if ((service == SVAccount::Mail) != (account.type == SVAccount::Type::Mail))
            continue;

        auto &row { d.own(std::make_unique<AKFormRow>(name, &uses.card)) };
        d.own(std::make_unique<AKIconTile>(icon, color, 22, &row.leading));
        auto &toggle { d.own(std::make_unique<AKSwitch>(account.uses(service), &row.trailing)) };
        toggle.onToggled.subscribe(&d, [this, id = account.id, service](bool on){
            const SVAccount *a { accounts->find(id) };

            if (!a)
                return;

            SVAccount changed { *a };
            changed.services = on ? (changed.services | service) : (changed.services & ~UInt32(service));
            accounts->update(changed);
        });
    }

    uses.updateSeparators();

    // Its details: the description can be changed
    auto &details { d.own(std::make_unique<AKFormSection>("Account Details", &d.content)) };
    auto &descriptionRow { d.own(std::make_unique<AKFormRow>("Description", &details.card)) };
    auto &description { d.own(std::make_unique<AKTextInput>("Description", &descriptionRow.trailing)) };
    description.setText(account.description);
    description.layout().setWidth(FieldWidth);

    // Mail: who its messages are from
    AKTextInput *fullName {};

    if (account.type == SVAccount::Type::Mail)
    {
        auto &row { d.own(std::make_unique<AKFormRow>("Full Name", &details.card)) };
        fullName = &d.own(std::make_unique<AKTextInput>("Full Name", &row.trailing));
        fullName->setText(account.fullName);
        fullName->layout().setWidth(FieldWidth);
    }

    std::vector<std::pair<std::string, std::string>> values { { "User Name", account.username } };

    if (account.type == SVAccount::Type::Mail)
    {
        if (account.email != account.username)
            values.insert(values.begin(), { "Email Address", account.email });

        values.emplace_back("Incoming Server", account.mail.incoming.address());
        values.emplace_back("Outgoing Server", account.mail.outgoing.address());
    }
    else
        values.emplace_back("Server", account.server);

    for (const auto &[label, value] : values)
    {
        auto &row { d.own(std::make_unique<AKFormRow>(label, &details.card)) };
        auto &text { d.own(std::make_unique<AKCoreTextEditor>(value, &row.trailing)) };
        text.setFontSize(13.f);
        text.setTextColor(AKTheme::SecondaryLabel);
        text.setSelectionColor(AKTheme::SelectedTextBackground);
        text.setSelectable(true);
    }

    details.updateSeparators();

    const auto save = [this, id = account.id, &description, fullName]{
        const SVAccount *a { accounts->find(id) };

        if (!a)
            return;

        SVAccount changed { *a };

        if (!description.text().empty())
            changed.description = description.text();

        if (fullName)
            changed.fullName = fullName->text();

        if (changed.description != a->description || changed.fullName != a->fullName)
            accounts->update(changed);
    };

    description.onSubmit.subscribe(&d, [save](const std::string &){ save(); });

    if (fullName)
        fullName->onSubmit.subscribe(&d, [save](const std::string &){ save(); });

    d.addButton("Delete Account…", MDialog::Role::Normal, [this, account]{
        // After this dialog closes
        CZTimer::OneShot(0, [this, account](CZTimer*){ confirmDelete(account); });
        return true;
    });

    d.addButton("Done", MDialog::Role::Default, [save]{
        save();
        return true;
    });

    openDialog(std::move(dialog));
}

void AccountsPane::confirmDelete(const SVAccount &account) noexcept
{
    auto dialog { std::make_unique<MDialog>("Delete the account \"" + account.description + "\"?",
        std::string(account.type != SVAccount::Type::Mail ? "Its calendars, reminders and contacts" :
                    account.mail.protocol == SVMailSettings::Protocol::POP ? "The messages downloaded and its password" : "Its messages and password") +
        " will be removed from this computer." + (account.type == SVAccount::Type::Mail && account.mail.protocol == SVMailSettings::Protocol::POP ? "" : " They stay in the server.")) };
    dialog->setIcon(IconOf(account), ColorOf(account));
    dialog->addButton("Cancel", MDialog::Role::Cancel);
    dialog->addButton("Delete", MDialog::Role::Default, [this, id = account.id]{
        accounts->remove(id);
        return true;
    });
    openDialog(std::move(dialog));
}

void AccountsPane::FitDialog(MDialog &dialog) noexcept
{
    if (!dialog.mapped())
        return;

    // Grows by itself (content overflowing), not shrinks
    dialog.layout().setHeight(dialog.minContentSize().height());
}

void AccountsPane::openDialog(std::unique_ptr<MDialog> dialog) noexcept
{
    auto *window { scene() ? dynamic_cast<MToplevel*>(scene()->window()) : nullptr };

    if (!window)
        return;

    // One at a time (the previous one, if any, goes away, and its sign-in with it)
    if (m_dialog)
        m_dialog->close();

    m_signIn.reset();
    m_signInSerial++;
    m_dialog = std::move(dialog);
    m_dialog->open(*window);
}
