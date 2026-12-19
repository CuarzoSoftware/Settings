#include <Panes/UserPane.h>
#include <CZ/Marco/Roles/MToplevel.h>
#include <CZ/AK/AKScene.h>
#include <CZ/AK/AKTheme.h>
#include <CZ/AK/Nodes/AKButton.h>
#include <CZ/Core/Events/CZColorSchemeEvent.h>
#include <CZ/Core/Events/CZPointerButtonEvent.h>
#include <algorithm>

using namespace CZ;
namespace fs = std::filesystem;

static constexpr SkScalar FieldWidth { 240.f };
static constexpr UInt32 SaveDelayMs { 1000 };
static constexpr Int32 FaceSize { 56 };

// Pictures to choose from, if some desktop installed them
static std::vector<fs::path> DefaultFaces() noexcept
{
    std::vector<fs::path> faces;
    std::error_code ec;

    for (const char *dir : { "/usr/local/share/pixmaps/faces", "/usr/share/pixmaps/faces" })
    {
        for (const auto &entry : fs::directory_iterator(dir, ec))
        {
            const std::string ext { entry.path().extension().string() };

            if (entry.is_regular_file(ec) && (ext == ".jpg" || ext == ".jpeg" || ext == ".png"))
                faces.push_back(entry.path());
        }

        if (!faces.empty())
            break;
    }

    std::sort(faces.begin(), faces.end());
    return faces;
}

UserPane::Field::Field(const std::string &title, const std::string &placeholder, AKNode *parent) noexcept :
    row(title, parent),
    input(placeholder, &row.trailing)
{
    input.layout().setWidth(FieldWidth);
}

UserPane::Picture::Picture(AKNode *parent) noexcept : AKPressable(CZBorderRadius::Make(42), parent)
{
    layout().setWidth(84.f);
    layout().setHeight(84.f);
    avatar.setPassive();

    // "Edit" over its bottom while hovered, like macOS's
    edit.setPassive();
    edit.setFontSize(11.f);
    edit.setFontStyle(SkFontStyle(SkFontStyle::kSemiBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant));
    edit.setTextColor(AKTheme::White);
    editPill.setPassive();
    editPill.layout().setPositionType(YGPositionTypeAbsolute);
    editPill.layout().setPosition(YGEdgeBottom, 10.f);
    editPill.layout().setAlignSelf(YGAlignCenter);
    editPill.layout().setPadding(YGEdgeHorizontal, 7.f);
    editPill.layout().setPadding(YGEdgeVertical, 1.f);
    editPill.setVisible(false);
    layout().setAlignItems(YGAlignCenter);
    updateState();
}

void UserPane::Picture::updateState() noexcept
{
    setBackgroundColor(SK_ColorTRANSPARENT);
    editPill.setVisible(hovered());
    avatar.setOpacity(pressed() ? 0.7f : hovered() ? 0.85f : 1.f);
}

UserPane::UserPane() noexcept : Pane("user", "Account")
{
    // Header: centered
    header.layout().setAlignItems(YGAlignCenter);
    header.layout().setGap(YGGutterRow, 4.f);
    header.layout().setMargin(YGEdgeTop, 8.f);
    picture.layout().setMargin(YGEdgeBottom, 6.f);
    picture.onClick.subscribe(this, [this](const CZPointerButtonEvent &){ choosePicture(); });
    name.setFontSize(20.f);
    name.setFontStyle(SkFontStyle(SkFontStyle::kBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant));
    email.setFontSize(13.f);

    // Name and email: the account's, saved a moment after the last edit (or on Enter)
    m_accountTimer.setCallback([this](CZTimer*){ saveAccount(false); });
    m_contactTimer.setCallback([this](CZTimer*){ saveContact(); });

    for (Field *f : { &nameField, &emailField })
    {
        f->input.onTextChanged.subscribe(this, [this](const std::string &){
            if (!m_loading)
                m_accountTimer.start(SaveDelayMs);
        });
        f->input.onSubmit.subscribe(this, [this](const std::string &){
            m_accountTimer.stop();
            saveAccount(true);
        });
    }

    for (Field *f : { &phoneField, &streetField, &cityField, &regionField, &postalField, &countryField })
    {
        f->input.onTextChanged.subscribe(this, [this](const std::string &){
            if (!m_loading)
                m_contactTimer.start(SaveDelayMs);
        });
        f->input.onSubmit.subscribe(this, [this](const std::string &){ m_contactTimer.stop(true); });
    }

    login.setFontSize(13.f);

    note.setFontSize(11.f);
    note.setWraps(true);
    note.layout().setMargin(YGEdgeHorizontal, 10.f);
    note.layout().setMargin(YGEdgeTop, -14.f);

    m_account.onChanged.subscribe(this, [this]{
        load();
        onChanged.notify();
    });
    m_account.onError.subscribe(this, [this](const std::string &message){
        showError("Your account couldn't be changed.", message);
    });

    m_contact = UserAccount::Contact::Load();
    load();
    updateColors();
}

UserPane::~UserPane() noexcept
{
    // Unsaved edits
    m_accountTimer.stop(true);
    m_contactTimer.stop(true);
}

void UserPane::paneShown() noexcept
{
    m_account.refresh();
}

void UserPane::colorSchemeEvent(const CZColorSchemeEvent &e)
{
    Pane::colorSchemeEvent(e);
    updateColors();
}

void UserPane::updateColors() noexcept
{
    name.setTextColor(AKTheme::Label);
    email.setTextColor(AKTheme::SecondaryLabel);
    login.setTextColor(AKTheme::SecondaryLabel);
    note.setTextColor(AKTheme::SecondaryLabel);
}

void UserPane::load() noexcept
{
    m_loading = true;

    // What's being edited stays as typed
    const auto set = [](AKTextInput &input, const std::string &text) {
        if (!input.editor.hasKeyboardFocus() && input.text() != text)
            input.setText(text);
    };

    if (!m_accountTimer.running())
    {
        set(nameField.input, m_account.realName());
        set(emailField.input, m_account.email());
    }

    if (!m_contactTimer.running())
    {
        set(phoneField.input, m_contact.phone);
        set(streetField.input, m_contact.street);
        set(cityField.input, m_contact.city);
        set(regionField.input, m_contact.region);
        set(postalField.input, m_contact.postalCode);
        set(countryField.input, m_contact.country);
    }

    const bool available { m_account.available() };
    nameField.input.setReadOnly(!available);
    emailField.input.setReadOnly(!available);
    login.setText(m_account.loginName());

    note.setText(available ?
        "Your name, email and picture are your account's: the login screen and other apps show them too. "
        "Phone and address are kept by System Settings." :
        "The accounts service (AccountsService) isn't running: your name and email can't be changed here.");

    m_loading = false;
    updateHeader();
}

void UserPane::updateHeader() noexcept
{
    if (m_account.picture().empty() || !picture.avatar.setPictureFromFile(m_account.picture()))
        picture.avatar.setPicture(nullptr);

    name.setText(m_account.realName());
    email.setText(m_account.email());
    email.setVisible(!m_account.email().empty());
}

void UserPane::saveAccount(bool submitted) noexcept
{
    std::string fullName { nameField.input.text() };
    fullName.erase(0, fullName.find_first_not_of(' '));
    fullName.erase(fullName.find_last_not_of(' ') + 1);

    // A name is needed: an empty one goes back to the account's
    if (fullName.empty())
        nameField.input.setText(m_account.realName());
    else
        m_account.setRealName(fullName);

    std::string address { emailField.input.text() };
    address.erase(std::remove(address.begin(), address.end(), ' '), address.end());

    // Maybe still being typed: told only on Enter
    if (!address.empty() && address.find('@') == std::string::npos)
    {
        if (submitted)
            showError("That isn't an email address.", "Type one like name@example.com.");

        updateHeader();
        return;
    }

    m_account.setEmail(address);
    updateHeader();
}

void UserPane::saveContact() noexcept
{
    m_contact.phone = phoneField.input.text();
    m_contact.street = streetField.input.text();
    m_contact.city = cityField.input.text();
    m_contact.region = regionField.input.text();
    m_contact.postalCode = postalField.input.text();
    m_contact.country = countryField.input.text();

    if (!m_contact.save())
        showError("Your contact information couldn't be saved.", UserAccount::Contact::File().string());
}

void UserPane::choosePicture() noexcept
{
    auto dialog { std::make_unique<MDialog>("Change Picture", "Choose one of these pictures, or a picture of yours.") };
    dialog->setIcon("account_circle", AKTheme::SystemBlue);
    MDialog &d { *dialog };

    const auto faces { DefaultFaces() };

    if (!faces.empty())
    {
        auto &grid { d.own(std::make_unique<AKContainer>(YGFlexDirectionRow, false, &d.content)) };
        grid.layout().setFlexWrap(YGWrapWrap);
        grid.layout().setGap(YGGutterAll, 10.f);
        grid.layout().setJustifyContent(YGJustifyCenter);
        grid.layout().setMaxWidth(5 * FaceSize + 4 * 10.f);
        grid.layout().setAlignSelf(YGAlignCenter);

        for (const auto &face : faces)
        {
            auto &tile { d.own(std::make_unique<AKPressable>(CZBorderRadius::Make(FaceSize / 2), &grid)) };
            tile.layout().setWidth(FaceSize);
            tile.layout().setHeight(FaceSize);
            auto &avatar { d.own(std::make_unique<AKAvatar>(FaceSize, &tile)) };
            avatar.setPassive();
            avatar.setPictureFromFile(face);

            tile.onClick.subscribe(this, [this, face](const CZPointerButtonEvent &){
                // After the click: closing destroys the tile
                CZTimer::OneShot(0, [this, face](CZTimer*){
                    if (m_dialog)
                        m_dialog->close();
                    setPicture(face);
                });
            });
        }
    }

    d.addButton("Cancel", MDialog::Role::Cancel);

    if (!m_account.picture().empty())
        d.addButton("Remove", MDialog::Role::Normal, [this]{
            CZTimer::OneShot(0, [this](CZTimer*){ setPicture({}); });
            return true;
        });

    d.addButton("Choose File…", MDialog::Role::Default, [this]{
        CZTimer::OneShot(0, [this](CZTimer*){
            MFileChooser::Options options;
            options.title = "Choose a Picture";
            options.acceptLabel = "Choose";
            options.filters = { { "Pictures", { "*.png", "*.jpg", "*.jpeg", "*.webp", "*.PNG", "*.JPG", "*.JPEG" }, { "image/png", "image/jpeg", "image/webp" } } };
            options.currentFilter = 0;

            if (const char *home { getenv("HOME") })
                options.folder = fs::path(home) / "Pictures";

            m_chooser.open(window(), options, [this](const std::vector<fs::path> &files, size_t){
                if (!files.empty())
                    setPicture(files.front());
            });
        });
        return true;
    });

    openDialog(std::move(dialog));
}

void UserPane::setPicture(const fs::path &path) noexcept
{
    if (!m_account.setPicture(path))
        showError("That picture couldn't be used.", path.filename().string());
    else
        updateHeader();
}

void UserPane::showError(const std::string &title, const std::string &message) noexcept
{
    auto dialog { std::make_unique<MDialog>(title, message) };
    dialog->setIcon("account_circle", AKTheme::SystemBlue);
    dialog->addButton("OK", MDialog::Role::Default);
    openDialog(std::move(dialog));
}

void UserPane::openDialog(std::unique_ptr<MDialog> dialog) noexcept
{
    auto *win { window() };

    if (!win)
        return;

    if (m_dialog)
        m_dialog->close();

    m_dialog = std::move(dialog);
    m_dialog->open(*win);
}

MToplevel *UserPane::window() const noexcept
{
    return scene() ? dynamic_cast<MToplevel*>(scene()->window()) : nullptr;
}
