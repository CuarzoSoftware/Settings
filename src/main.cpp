#include <CZ/Marco/MApp.h>
#include <CZ/Marco/Roles/MAboutWindow.h>
#include <CZ/Heaven/Client/HNClient.h>
#include <Window/SettingsWindow.h>
#include <Window/AccessPrompt.h>
#include <cstring>
#include <memory>

using namespace CZ;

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

    app->setAbout(MAboutWindow::Info {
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
        .icon = "preferences-system" });

    // The bar's "Settings…" item: this is them
    if (auto heaven { app->heaven() })
        heaven->onSettings.subscribe(&window, [heaven, &window]{ window.activate(heaven->activationToken()); });

    window.setMapped(true);
    return app->run();
}
