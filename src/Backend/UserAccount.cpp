#include <Backend/UserAccount.h>
#include <CZ/AK/AKPicture.h>
#include <CZ/AK/Nodes/AKAvatar.h>
#include <CZ/XDG/XDGINI.h>
#include <CZ/skia/core/SkBitmap.h>
#include <CZ/skia/core/SkCanvas.h>
#include <CZ/skia/core/SkImage.h>
#include <CZ/skia/core/SkStream.h>
#include <CZ/skia/encode/SkPngEncoder.h>
#include <systemd/sd-bus.h>
#include <fstream>
#include <sstream>
#include <unistd.h>
#include <pwd.h>

using namespace CZ;
namespace fs = std::filesystem;

static constexpr const char *Service { "org.freedesktop.Accounts" };
static constexpr const char *UserIface { "org.freedesktop.Accounts.User" };
static constexpr int PictureSize { 512 };

static fs::path ConfigDir() noexcept
{
    if (const char *c { getenv("XDG_CONFIG_HOME") }; c && *c)
        return c;

    const char *home { getenv("HOME") };
    return fs::path(home ? home : "") / ".config";
}

static fs::path HomeDir() noexcept
{
    if (const char *home { getenv("HOME") }; home && *home)
        return home;

    const passwd *pw { getpwuid(getuid()) };
    return pw && pw->pw_dir ? pw->pw_dir : "";
}

// Written next to it, then renamed over it
static bool WriteFile(const fs::path &path, const std::string &data) noexcept
{
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    const fs::path tmp { path.string() + ".tmp" };

    {
        std::ofstream f { tmp, std::ios::trunc | std::ios::binary };

        if (!f || !f.write(data.data(), std::streamsize(data.size())) || !f.flush())
            return false;
    }

    fs::rename(tmp, path, ec);

    if (ec)
        fs::remove(tmp, ec);

    return !ec;
}

// The account's object path, empty without AccountsService (worker thread)
static std::string UserPath(sd_bus *bus) noexcept
{
    if (!bus)
        return {};

    sd_bus_message *reply {};
    std::string path;

    if (sd_bus_call_method(bus, Service, "/org/freedesktop/Accounts", "org.freedesktop.Accounts",
                           "FindUserById", nullptr, &reply, "x", Int64(getuid())) >= 0)
    {
        const char *p {};

        if (sd_bus_message_read(reply, "o", &p) >= 0 && p)
            path = p;

        sd_bus_message_unref(reply);
    }

    return path;
}

/* -------------------------------------------- Contact -------------------------------------------- */

fs::path UserAccount::Contact::File() noexcept
{
    return ConfigDir() / "cz-settings" / "profile.conf";
}

UserAccount::Contact UserAccount::Contact::Load() noexcept
{
    Contact c;
    std::error_code ec;

    if (!fs::is_regular_file(File(), ec))
        return c;

    auto ini { XDGINI::LoadFile(File()) };

    if (!ini)
        return c;

    const auto group { ini->find("Contact") };

    if (group == ini->end())
        return c;

    const auto get = [&](const char *key) -> std::string {
        const auto v { group->second.find(key) };
        return v == group->second.end() ? std::string() : v->second;
    };

    c.phone = get("Phone");
    c.street = get("Street");
    c.city = get("City");
    c.region = get("Region");
    c.postalCode = get("PostalCode");
    c.country = get("Country");
    return c;
}

bool UserAccount::Contact::save() const noexcept
{
    // One line each
    const auto line = [](std::string s) {
        for (char &ch : s)
            if (ch == '\n' || ch == '\r')
                ch = ' ';
        return s;
    };

    std::ostringstream o;
    o << "[Contact]\n"
      << "Phone=" << line(phone) << '\n'
      << "Street=" << line(street) << '\n'
      << "City=" << line(city) << '\n'
      << "Region=" << line(region) << '\n'
      << "PostalCode=" << line(postalCode) << '\n'
      << "Country=" << line(country) << '\n';
    return WriteFile(File(), o.str());
}

/* ------------------------------------------ UserAccount ------------------------------------------ */

UserAccount::UserAccount() noexcept
{
    m_login = AKAvatar::UserLoginName();
    m_realName = AKAvatar::UserRealName();
    m_picture = AKAvatar::UserPicturePath();
    refresh();
}

void UserAccount::refresh() noexcept
{
    CZWeak<UserAccount> weak { this };

    m_worker.run([weak](sd_bus *bus) -> std::function<void()> {
        const std::string path { UserPath(bus) };

        if (path.empty())
            return [weak]{ if (weak) { weak->m_available = false; weak->onChanged.notify(); } };

        const auto get = [&](const char *name) {
            char *value {};
            std::string s;

            if (sd_bus_get_property_string(bus, Service, path.c_str(), UserIface, name, nullptr, &value) >= 0 && value)
            {
                s = value;
                free(value);
            }

            return s;
        };

        std::string realName { get("RealName") }, email { get("Email") }, icon { get("IconFile") };

        return [weak, realName, email, icon]{
            if (!weak)
                return;

            std::error_code ec;
            weak->m_available = true;
            weak->m_realName = realName.empty() ? weak->m_login : realName;
            weak->m_email = email;
            weak->m_picture = !icon.empty() && fs::is_regular_file(icon, ec) ? fs::path(icon) : AKAvatar::UserPicturePath();
            weak->onChanged.notify();
        };
    });
}

void UserAccount::call(const char *method, const std::string &value) noexcept
{
    CZWeak<UserAccount> weak { this };
    const std::string m { method };

    m_worker.run([weak, m, value](sd_bus *bus) -> std::function<void()> {
        const std::string path { UserPath(bus) };
        std::string error;

        if (path.empty())
            error = "The accounts service (AccountsService) isn't available.";
        else
        {
            sd_bus_error e = SD_BUS_ERROR_NULL;

            // Polkit may ask (allow interaction): AccountsService waits for it
            sd_bus_message *msg {};

            if (sd_bus_message_new_method_call(bus, &msg, Service, path.c_str(), UserIface, m.c_str()) >= 0)
            {
                sd_bus_message_set_allow_interactive_authorization(msg, 1);
                sd_bus_message_append(msg, "s", value.c_str());

                if (sd_bus_call(bus, msg, 0, &e, nullptr) < 0)
                    error = e.message ? e.message : "The account couldn't be changed.";

                sd_bus_message_unref(msg);
            }
            else
                error = "The account couldn't be changed.";

            sd_bus_error_free(&e);
        }

        return [weak, error]{
            if (!weak)
                return;

            if (!error.empty())
                weak->onError.notify(error);

            weak->refresh();
        };
    });
}

void UserAccount::setRealName(const std::string &name) noexcept
{
    if (name.empty() || name == m_realName)
        return;

    m_realName = name;
    call("SetRealName", name);
}

void UserAccount::setEmail(const std::string &email) noexcept
{
    if (email == m_email)
        return;

    m_email = email;
    call("SetEmail", email);
}

bool UserAccount::setPicture(const fs::path &image) noexcept
{
    const fs::path face { HomeDir() / ".face" };
    std::error_code ec;

    if (image.empty())
    {
        fs::remove(face, ec);
        m_picture.clear();

        if (m_available)
            call("SetIconFile", "");
        else
            onChanged.notify();

        return true;
    }

    // Covering a square, then its center
    const SkBitmap decoded { AKPicture::DecodeFile(image, [](SkISize size){
        return AKPicture::Covering(size, SkISize::Make(PictureSize, PictureSize)); }) };

    if (decoded.empty())
        return false;

    const int side { std::min({ decoded.width(), decoded.height(), PictureSize }) };
    SkBitmap square;

    if (!square.tryAllocN32Pixels(side, side))
        return false;

    {
        SkCanvas canvas { square };
        canvas.clear(SK_ColorTRANSPARENT);
        const SkRect src { SkRect::MakeXYWH((decoded.width() - side) * 0.5f, (decoded.height() - side) * 0.5f, SkScalar(side), SkScalar(side)) };
        canvas.drawImageRect(decoded.asImage(), src, SkRect::MakeWH(side, side), SkSamplingOptions(SkFilterMode::kLinear),
                             nullptr, SkCanvas::kStrict_SrcRectConstraint);
    }

    SkDynamicMemoryWStream stream;

    if (!SkPngEncoder::Encode(&stream, square.pixmap(), {}))
        return false;

    const auto data { stream.detachAsData() };

    // ~/.face: read by other desktops (and by us without AccountsService)
    if (!WriteFile(face, std::string(static_cast<const char*>(data->data()), data->size())))
        return false;

    fs::permissions(face, fs::perms::owner_read | fs::perms::owner_write | fs::perms::group_read | fs::perms::others_read, ec);
    m_picture = face;

    // AccountsService copies it (to /var/lib/AccountsService/icons)
    if (m_available)
        call("SetIconFile", face.string());
    else
        onChanged.notify();

    return true;
}
