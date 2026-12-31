#include <Backend/InputMethod.h>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <unistd.h>

namespace fs = std::filesystem;

static std::string Trim(const std::string &str) noexcept
{
    const auto b { str.find_first_not_of(" \t\r\n") };
    return b == std::string::npos ? std::string() : str.substr(b, str.find_last_not_of(" \t\r\n") - b + 1);
}

static bool InPath(const std::string &program) noexcept
{
    const char *path { getenv("PATH") };
    std::istringstream dirs { path ? path : "/usr/local/bin:/usr/bin:/bin" };

    for (std::string dir; std::getline(dirs, dir, ':');)
        if (!dir.empty() && access((dir + "/" + program).c_str(), X_OK) == 0)
            return true;

    return false;
}

static std::string IfInPath(const std::string &program) noexcept
{
    return InPath(program) ? program : std::string();
}

fs::path InputMethodSettings::FilePath() noexcept
{
    if (const char *config { getenv("XDG_CONFIG_HOME") }; config && config[0] == '/')
        return fs::path(config) / "cz-text-input" / "settings.conf";

    if (const char *home { getenv("HOME") })
        return fs::path(home) / ".config" / "cz-text-input" / "settings.conf";

    return {};
}

InputMethodSettings InputMethodSettings::Load() noexcept
{
    InputMethodSettings s;
    std::ifstream file { FilePath() };

    for (std::string line; std::getline(file, line);)
    {
        const auto eq { line.find('=') };

        if (line.empty() || line[0] == '#' || line[0] == '[' || eq == std::string::npos)
            continue;

        const std::string key { Trim(line.substr(0, eq)) }, value { Trim(line.substr(eq + 1)) };

        if (key == "InputMethod")
            s.method = value;
        else if (key == "Command")
            s.command = value;
    }

    return s;
}

void InputMethodSettings::save() const noexcept
{
    const auto path { FilePath() };

    if (path.empty())
        return;

    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);

    // Written aside and renamed: cz-text-input (watching it) never reads half of it
    const auto tmp { fs::path(path).concat(".tmp") };

    {
        std::ofstream file { tmp, std::ios::trunc };

        if (!file)
            return;

        file << "# Written by System Settings (Keyboard), applied by cz-text-input\n"
             << "[TextInput]\n"
             << "InputMethod=" << method << "\n"
             << "Command=" << command << "\n";
    }

    fs::rename(tmp, path, ec);
}

std::vector<InputMethodSettings::Known> InputMethodSettings::Installed() noexcept
{
    std::vector<Known> list;

    // Its panel is what connects to the compositor
    for (const char *panel : { "/usr/libexec/ibus-ui-gtk3", "/usr/lib/ibus/ibus-ui-gtk3", "/usr/lib/ibus-ui-gtk3" })
        if (access(panel, X_OK) == 0)
        {
            list.push_back({ "ibus", "IBus", IfInPath("ibus-setup") });
            break;
        }

    if (InPath("fcitx5"))
        list.push_back({ "fcitx5", "Fcitx 5", IfInPath("fcitx5-configtool") });

    return list;
}

bool InputMethodSettings::Available() noexcept
{
    return InPath("cz-text-input");
}
