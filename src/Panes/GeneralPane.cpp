#include <Panes/GeneralPane.h>
#include <CZ/XDG/XDGBrowser.h>
#include <CZ/XDG/XDGDesktopEntry.h>
#include <CZ/XDG/XDGKit.h>
#include <CZ/XDG/XDGTerminal.h>
#include <algorithm>
#include <filesystem>

using namespace CZ;

GeneralPane::GeneralPane() noexcept : Pane("general", "General")
{
    m_xdgkit = XDGKit::Make();
    browserRow.setSubtitle("Opens the links of other apps");
    browser.onSelected.subscribe(this, [this](size_t i){
        if (i < m_browsers.size() && !XDGBrowser::SetDefault(*m_xdgkit, m_browsers[i]))
            loadBrowsers(); // Not saved: back to the one it is
    });

    terminalRow.setSubtitle("Used by \u201cLaunch Terminal from Here\u201d");
    terminal.onSelected.subscribe(this, [this](size_t i){
        if (i < m_terminals.size() && !XDGTerminal::SetDefault(*m_xdgkit, m_terminals[i]))
            loadTerminals(); // Not saved: back to the one it is
    });

    loadBrowsers();
    loadTerminals();
}

void GeneralPane::paneShown() noexcept
{
    loadBrowsers();
    loadTerminals();
}

static std::string Program(const XDGDesktopEntry &entry) noexcept
{
    const std::string program { std::filesystem::path(entry.exec.substr(0, entry.exec.find(' '))).filename().string() };
    return program.empty() || program == "flatpak" || program == "env" ? entry.id : program;
}

// Fills @p button with the apps of @p list, @p current selected, and @p ids with their ids
static void SetApps(MPopUpButton &button, std::vector<std::string> &ids, const std::vector<std::shared_ptr<const XDGDesktopEntry>> &list,
                    const std::shared_ptr<const XDGDesktopEntry> &current) noexcept
{
    std::vector<std::string> names;
    size_t selected { AKPopUpButton::None };
    ids.clear();

    for (const auto &entry : list)
    {
        // Several may have the same name (e.g. Terminal): their programs tell them apart (Flatpaks', their ids)
        const bool repeated { std::count_if(list.begin(), list.end(), [&entry](const auto &e){ return e->name == entry->name; }) > 1 };

        if (current && entry->id == current->id)
            selected = names.size();

        names.emplace_back(repeated ? entry->name + " (" + Program(*entry) + ")" : entry->name);
        ids.emplace_back(entry->id);
    }

    const bool none { names.empty() };
    button.setItems(none ? std::vector<std::string> { "None installed" } : names, none ? 0 : selected);
    button.setEnabled(!none);
}

void GeneralPane::loadBrowsers() noexcept
{
    SetApps(browser, m_browsers, XDGBrowser::List(*m_xdgkit), XDGBrowser::Default(*m_xdgkit));
}

void GeneralPane::loadTerminals() noexcept
{
    SetApps(terminal, m_terminals, XDGTerminal::List(*m_xdgkit), XDGTerminal::Default(*m_xdgkit));
}
