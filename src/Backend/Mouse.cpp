#include <Backend/Mouse.h>
#include <CZ/Core/Utils/CZProcess.h>

void MouseSettings::exportDoubleClick() const noexcept
{
    CZ::CZProcess::SpawnDetached({ "gsettings", "set", "org.gnome.desktop.peripherals.mouse", "double-click", std::to_string(doubleClickMs) });
}
