#include <CZ/Marco/MApp.h>
#include <CZ/Marco/MAppRequest.h>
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

    // E.g. `cz-settings displays`: opens that section, `cz-settings user` the account (unknown ones are ignored)
    MAppRequest request;

    if (argc > 1)
    {
        request.action = "show";
        request.parameters = { argv[1] };
    }

    // Already running: that one comes forward
    if (request.send("org.cuarzo.Settings"))
        return 0;

    // Displays: wlr-output-management
    MOptions options;
    options.extensions.add(MOutputManagerExt);
    auto app { MApp::Make(options) };

    if (!app)
        return 1;

    // Matches the desktop entry (dock icon, window grouping).
    app->setAppId("org.cuarzo.Settings");

    SettingsWindow window;

    if (!request.action.empty())
        window.show(request.parameter());

    app->setRequestHandler([&window](const MAppRequest &request){
        if (request.action == "show")
            window.show(request.parameter());

        window.activate(request.activationToken);
    });

    // Like macOS's System Settings: closing the window quits the app.
    window.onMappedChanged.subscribe(&window, [&window, &app]{
        if (!window.mapped())
            app->exit();
    });

    MAboutWindow::Info about { MAboutWindow::Info::Cuarzo("Settings") };
    about.name = "System Settings";
    about.version = APP_VERSION;
    about.description = "Set up your computer: networks, displays, sound, the keyboard, the mouse, Internet accounts and more.";
    about.icon = "preferences-system";
    app->setAbout(about);

    // The bar's "Settings…" item: this is them
    if (auto heaven { app->heaven() })
        heaven->onSettings.subscribe(&window, [heaven, &window]{ window.activate(heaven->activationToken()); });

    window.setMapped(true);
    return app->run();
}
