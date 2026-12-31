#include <Backend/InputMethod.h>
#include <CZ/Core/Utils/CZProcess.h>
#include <unistd.h>

using namespace CZ;

std::vector<InputMethodSettings::Known> InputMethodSettings::Installed() noexcept
{
    std::vector<Known> list;

    // Its panel is what connects to the compositor
    for (const char *panel : { "/usr/libexec/ibus-ui-gtk3", "/usr/lib/ibus/ibus-ui-gtk3", "/usr/lib/ibus-ui-gtk3" })
        if (access(panel, X_OK) == 0)
        {
            list.push_back({ "ibus", "IBus", CZProcess::Find("ibus-setup") });
            break;
        }

    if (!CZProcess::Find("fcitx5").empty())
        list.push_back({ "fcitx5", "Fcitx 5", CZProcess::Find("fcitx5-configtool") });

    return list;
}

bool InputMethodSettings::Available() noexcept
{
    return !CZProcess::Find("cz-text-input").empty();
}
