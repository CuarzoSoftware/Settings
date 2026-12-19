#include <Backend/DisplaySettings.h>
#include <CZ/Marco/Extensions/MOutputHead.h>
#include <cstdlib>
#include <fstream>
#include <sstream>

using namespace CZ;
namespace fs = std::filesystem;

static std::string Trim(const std::string &str) noexcept
{
    const auto b { str.find_first_not_of(" \t\r\n") };

    if (b == std::string::npos)
        return {};

    return str.substr(b, str.find_last_not_of(" \t\r\n") - b + 1);
}

// As Crystals' OutputConfig: section names can't hold these
static std::string Clean(const std::string &text) noexcept
{
    std::string s { Trim(text) };

    for (char &c : s)
        if (c == '[' || c == ']' || c == '/' || c == '+' || c == '\n' || c == '=')
            c = '_';

    return s;
}

fs::path DisplaySettings::FilePath() noexcept
{
    fs::path dir;

    if (const char *config { getenv("XDG_CONFIG_HOME") }; config && config[0] == '/')
        dir = config;
    else if (const char *home { getenv("HOME") })
        dir = fs::path(home) / ".config";
    else
        return {};

    return dir / "cz-crystals" / "displays.conf";
}

std::string DisplaySettings::Id(const MOutputHead &head) noexcept
{
    std::string id { Clean(head.props().make) };

    for (const auto &part : { head.props().model, head.props().serialNumber })
        if (const std::string p { Clean(part) }; !p.empty())
            id += (id.empty() ? "" : " ") + p;

    return id.empty() ? "Connector " + Clean(head.props().name) : id;
}

DisplaySettings DisplaySettings::Load() noexcept
{
    DisplaySettings s;
    std::ifstream file { FilePath() };
    std::string line, group;

    while (std::getline(file, line))
    {
        line = Trim(line);

        if (line.empty() || line[0] == '#')
            continue;

        if (line[0] == '[')
        {
            group = Trim(line.substr(1, line.find(']') - 1));
            continue;
        }

        const auto eq { line.rfind('=') };

        if (eq == std::string::npos || group != "Oversampling")
            continue;

        const std::string value { Trim(line.substr(eq + 1)) };
        s.oversampling[Trim(line.substr(0, eq))] = !(value == "false" || value == "0");
    }

    return s;
}

bool DisplaySettings::save() const noexcept
{
    const fs::path path { FilePath() };

    if (path.empty())
        return false;

    std::ostringstream o;
    o << "# Written by System Settings (Displays), applied by Crystals right away\n"
      << "[Oversampling]\n";

    for (const auto &[id, enabled] : oversampling)
        o << id << '=' << (enabled ? "true" : "false") << '\n';

    // Written aside and renamed: never read half written
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    const fs::path tmp { path.string() + ".tmp" };

    {
        std::ofstream f { tmp, std::ios::trunc };

        if (!f || !(f << o.str()) || !f.flush())
            return false;
    }

    fs::rename(tmp, path, ec);
    return !ec;
}

bool DisplaySettings::oversamplingEnabled(const MOutputHead &head) const noexcept
{
    const auto it { oversampling.find(Id(head)) };
    return it == oversampling.end() || it->second;
}

void DisplaySettings::setOversampling(const MOutputHead &head, bool enabled) noexcept
{
    oversampling[Id(head)] = enabled;
}
