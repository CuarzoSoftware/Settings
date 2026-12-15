#include <CZ/Marco/MApp.h>
#include <Window/SettingsWindow.h>
#include <Window/AccessPrompt.h>
#include <cstring>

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

    window.setMapped(true);
    return app->run();
}
