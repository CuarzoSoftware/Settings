#include <Backend/AlertSettings.h>
#include <unistd.h>

static constexpr const char *SoundThemeDir { "/usr/share/sounds/freedesktop/stereo/" };

const std::vector<AlertSettings::Sound> &AlertSettings::Sounds() noexcept
{
    static const std::vector<Sound> sounds { []{
        const std::pair<const char*, const char*> known[] {
            { "bell",                "Bell" },
            { "complete",            "Complete" },
            { "dialog-information",  "Information" },
            { "dialog-warning",      "Warning" },
            { "dialog-error",        "Error" },
            { "message",             "Message" },
            { "message-new-instant", "Instant Message" },
            { "window-attention",    "Attention" },
            { "window-question",     "Question" },
            { "alarm-clock-elapsed", "Alarm" },
        };

        std::vector<Sound> list;

        for (const auto &[id, name] : known)
        {
            const std::string path { std::string(SoundThemeDir) + id + ".oga" };

            if (access(path.c_str(), R_OK) == 0)
                list.push_back({ id, name, path });
        }

        return list;
    }() };

    return sounds;
}

std::string AlertSettings::SoundPath(const std::string &id) noexcept
{
    for (const auto &s : Sounds())
        if (s.id == id)
            return s.path;

    return {};
}
