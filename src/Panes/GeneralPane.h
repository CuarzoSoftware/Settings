#ifndef GENERALPANE_H
#define GENERALPANE_H

#include <Panes/Pane.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKFormRow.h>
#include <CZ/Marco/Nodes/MPopUpButton.h>
#include <CZ/XDG/XDG.h>
#include <memory>
#include <string>
#include <vector>

/**
 * @brief General: the default apps, the web browser (see XDGBrowser) and the terminal (see XDGTerminal).
 */
class GeneralPane final : public Pane
{
public:
    GeneralPane() noexcept;

    CZ::AKFormSection apps { "Default apps", this };
    CZ::AKFormRow browserRow { "Default web browser", &apps.card };
    CZ::MPopUpButton browser { {}, &browserRow.trailing };
    CZ::AKFormRow terminalRow { "Default terminal", &apps.card };
    CZ::MPopUpButton terminal { {}, &terminalRow.trailing };

    /// Read again: an app may have been installed, or chosen elsewhere, meanwhile.
    void paneShown() noexcept override;

private:
    void loadBrowsers() noexcept;
    void loadTerminals() noexcept;
    std::shared_ptr<CZ::XDGKit> m_xdgkit;
    std::vector<std::string> m_browsers, m_terminals; // The ids of the items
};

#endif // GENERALPANE_H
