#include <CZ/Marco/MApp.h>
#include <CZ/Marco/Roles/MAboutWindow.h>
#include <CZ/Heaven/Client/HNClient.h>
#include <Window/SettingsWindow.h>
#include <Window/AccessPrompt.h>
#include <cstring>
#include <memory>

using namespace CZ;

/// The app in the menu bar (Heaven): its name, and the items of the menu with it. It has no menus of
/// its own (the bar shows the window's).
static std::shared_ptr<HNClientAPI::HNClient> ConnectMenuBar(MApp &app, SettingsWindow &window, MAboutWindow &about) noexcept
{
    auto heaven { HNClientAPI::HNClient::GetOrMake() };

    if (!heaven)
        return {};

    auto *client { heaven.get() };
    client->setName("System Settings");

    // How the bar knows which windows are its
    client->setPrivateHandle(app.privateHandle());
    app.onPrivateHandleChanged.subscribe(&window, [client, &app]{
        client->setPrivateHandle(app.privateHandle());
        client->commit();
    });

    client->onAbout.subscribe(&about, [client, &about]{ about.open(client->activationToken()); });
    client->onSettings.subscribe(&window, [client, &window]{ window.activate(client->activationToken()); }); // This is them
    client->onQuit.subscribe(&app, [&app]{ app.exit(); });
    client->commit();
    return heaven;
}

int main(int argc, char *argv[])
{
    // `cz-settings --account-access <app id>`: asks whether an app may use the Internet accounts
    // (run by SVAccounts::requestAccess())
    if (argc > 1 && std::strcmp(argv[1], "--account-access") == 0)
        return RunAccessPrompt(argc > 2 ? argv[2] : "");

    // Displays: wlr-output-management
    MOptions options;
    options.extensions.add(MOutputManagerExt);
    auto app { MApp::Make(options) };

    if (!app)
        return 1;

    // Matches the desktop entry (dock icon, window grouping).
    app->setAppId("org.cuarzo.Settings");

    SettingsWindow window;

    // E.g. `cz-settings displays`: opens that section (unknown ones are ignored)
    if (argc > 1)
        window.show(argv[1]);

    // Like macOS's System Settings: closing the window quits the app.
    window.onMappedChanged.subscribe(&window, [&window, &app]{
        if (!window.mapped())
            app->exit();
    });

    MAboutWindow about { MAboutWindow::Info {
        .name = "System Settings",
        .version = APP_VERSION,
        .description = "Set up your computer: networks, displays, sound, the keyboard, the mouse, Internet accounts and more.",
        .details = {
            { "Developer", "Eduardo Hopperdietzel" },
            { "Contact", "ehopperdietzel@gmail.com", "mailto:ehopperdietzel@gmail.com" },
            { "Source Code", "github.com/CuarzoSoftware/Settings", "https://github.com/CuarzoSoftware/Settings" },
            { "Report a Bug", "Issues on GitHub", "https://github.com/CuarzoSoftware/Settings/issues" },
            { "License", "GNU LGPL 2.1", "https://github.com/CuarzoSoftware/Settings/blob/main/LICENSE" },
            { "Part of", "Cuarzo Desktop", "https://github.com/CuarzoSoftware/Cuarzo" } },
        .copyright = "Copyright © 2026 Eduardo Hopperdietzel",
        .icon = "preferences-system" } };
    const auto heaven { ConnectMenuBar(*app, window, about) };

    window.setMapped(true);
    return app->run();
}
