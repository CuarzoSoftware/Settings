#include <Panes/GeneralPane.h>
#include <CZ/XDG/XDGDesktopEntry.h>
#include <CZ/XDG/XDGKit.h>
#include <CZ/XDG/XDGTerminal.h>
#include <algorithm>
#include <filesystem>

using namespace CZ;

GeneralPane::GeneralPane() noexcept : Pane("general", "General")
{
    m_xdgkit = XDGKit::Make();
    terminalRow.setSubtitle("Used by \u201cLaunch Terminal from Here\u201d");
    terminal.onSelected.subscribe(this, [this](size_t i){
        if (i < m_terminals.size() && !XDGTerminal::SetDefault(*m_xdgkit, m_terminals[i]))
            loadTerminals(); // Not saved: back to the one it is
    });

    loadTerminals();
}

void GeneralPane::paneShown() noexcept
{
    loadTerminals();
}

static std::string Program(const XDGDesktopEntry &entry) noexcept
{
    const std::string program { std::filesystem::path(entry.exec.substr(0, entry.exec.find(' '))).filename().string() };
    return program.empty() || program == "flatpak" || program == "env" ? entry.id : program;
}

void GeneralPane::loadTerminals() noexcept
{
    const auto list { XDGTerminal::List(*m_xdgkit) };
    const auto current { XDGTerminal::Default(*m_xdgkit) };
    std::vector<std::string> names;
    size_t selected { AKPopUpButton::None };
    m_terminals.clear();

    for (const auto &entry : list)
    {
        // Several may just be called Terminal: their programs tell them apart (Flatpaks', their ids)
        const bool repeated { std::count_if(list.begin(), list.end(), [&entry](const auto &e){ return e->name == entry->name; }) > 1 };

        if (current && entry->id == current->id)
            selected = names.size();

        names.emplace_back(repeated ? entry->name + " (" + Program(*entry) + ")" : entry->name);
        m_terminals.emplace_back(entry->id);
    }

    const bool none { names.empty() };
    terminal.setItems(none ? std::vector<std::string> { "None installed" } : names, none ? 0 : selected);
    terminal.setEnabled(!none);
}
