#include <Window/AccessPrompt.h>
#include <Backend/AppNames.h>
#include <CZ/Services/SVAccounts.h>
#include <CZ/Marco/MApp.h>
#include <CZ/Marco/Roles/MDialog.h>
#include <CZ/AK/AKTheme.h>
#include <algorithm>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

using namespace CZ;

/// Held while a prompt is shown (one at a time), released when the process exits.
static void WaitForOtherPrompts() noexcept
{
    const char *runtime { getenv("XDG_RUNTIME_DIR") };

    if (!runtime || runtime[0] != '/')
        return;

    const std::string path { std::string(runtime) + "/cz-accounts-prompt.lock" };
    const int fd { open(path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600) };

    if (fd >= 0)
        flock(fd, LOCK_EX); // Kept open on purpose
}

int RunAccessPrompt(const std::string &appId) noexcept
{
    // An app id, not a path or an option
    if (appId.empty() || appId[0] == '-' || appId.find_first_of("/ \t\n") != std::string::npos)
        return 2;

    WaitForOtherPrompts();

    // Before SVAccounts (its event sources need the app's event loop)
    auto app { MApp::Make() };

    if (!app)
        return 1;

    app->setAppId(SVAccounts::ManagerAppId);
    auto accounts { SVAccounts::GetOrMake() };

    // Answered meanwhile (e.g. by the prompt this one waited for)
    if (const auto access { accounts->access(appId) }; access != SVAccounts::Access::Undecided)
        return access == SVAccounts::Access::Allowed ? 0 : 1;

    const std::string name { AppName(appId) };
    std::string message { "It will be able to use your accounts" };

    // Which ones
    for (size_t i = 0; i < accounts->accounts().size(); i++)
        message += (i ? ", " : " (") + accounts->accounts()[i].description + (i + 1 == accounts->accounts().size() ? ")" : "");

    message += ", including their passwords. You can change this later in System Settings › Internet Accounts.";

    MDialog dialog { "“" + name + "” would like to access your Internet accounts.", message };
    dialog.setIcon("alternate_email", AKTheme::SystemBlue);

    bool allowed { false };

    // Not a Cancel button: closing the dialog answers nothing
    dialog.addButton("Don't Allow", MDialog::Role::Normal, [&]{
        accounts->setAccess(appId, SVAccounts::Access::Denied);
        return true;
    });

    dialog.addButton("Allow", MDialog::Role::Default, [&]{
        accounts->setAccess(appId, SVAccounts::Access::Allowed);
        allowed = true;
        return true;
    });

    dialog.onMappedChanged.subscribe(&dialog, [&]{
        if (!dialog.mapped())
            app->exit();
    });

    // Its own window: mapped with its content's size (like MDialog::open())
    const SkISize content { dialog.minContentSize() };
    dialog.layout().setWidth(std::max(SkScalar(content.width()), MDialog::Width));
    dialog.layout().setHeight(content.height());

    // A fixed size: shown floating by tiling compositors too
    const SkISize size { Int32(std::max(SkScalar(content.width()), MDialog::Width)), content.height() };
    dialog.setMinSize(size);
    dialog.setMaxSize(size);
    dialog.setMapped(true);
    app->run();
    return allowed ? 0 : 1;
}
