#include <Shared/Wallpapers.h>
#include <CZ/XDG/XDGINI.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Core/Utils/CZPaths.h>
#include <CZ/Core/Utils/CZStringUtils.h>
#include <algorithm>
#include <cctype>
#include <charconv>
#include <map>
#include <set>

using namespace CZ;
namespace fs = std::filesystem;

// The formats thumbnails can be made of (see AKPicture::DecodeFile())
static bool IsPicture(const fs::path &path) noexcept
{
    const std::string ext { CZStringUtils::Lower(path.extension().string()) };
    return ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".webp";
}

// "Name_day" and "Name_night" (or _light and _dark): the same as CZ::AKDesktopBackground::SplitName(),
// without Kay (the schedule task uses this too)
enum class Version { Still, Day, Night };

static std::pair<std::string, Version> SplitName(const fs::path &path) noexcept
{
    const std::string stem { path.stem().string() };
    const std::string lower { CZStringUtils::Lower(stem) };

    static const std::pair<const char *, Version> suffixes[] {
        { "_day", Version::Day }, { "_night", Version::Night }, { "_light", Version::Day }, { "_dark", Version::Night } };

    for (const auto &[suffix, version] : suffixes)
    {
        const std::string_view s { suffix };

        if (lower.size() > s.size() && lower.ends_with(s))
            return { stem.substr(0, stem.size() - s.size()), version };
    }

    return { stem, Version::Still };
}

static bool Less(const Wallpaper &a, const Wallpaper &b) noexcept
{
    const std::string la { CZStringUtils::Fold(a.name) }, lb { CZStringUtils::Fold(b.name) };
    return la != lb ? la < lb : a.day < b.day;
}

static void Collect(const fs::path &dir, int depth, std::vector<fs::path> &files) noexcept
{
    std::error_code ec;

    for (const auto &entry : fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec))
    {
        const auto &path { entry.path() };

        if (path.filename().string().starts_with('.'))
            continue;

        if (entry.is_directory(ec))
        {
            if (depth > 0)
                Collect(path, depth - 1, files);
        }
        else if (entry.is_regular_file(ec) && IsPicture(path))
            files.push_back(path);
    }
}

std::string Wallpapers::DisplayName(const std::string &base) noexcept
{
    std::string name { base };
    std::replace(name.begin(), name.end(), '_', ' ');
    std::replace(name.begin(), name.end(), '-', ' ');

    if (!name.empty())
        name.front() = char(std::toupper((unsigned char)name.front()));

    return name;
}

std::vector<Wallpaper> Wallpapers::Scan(const fs::path &dir, int depth) noexcept
{
    std::vector<fs::path> files;
    Collect(dir, depth, files);

    // Day and night versions of the same base name (in the same folder) go together
    struct Versions { fs::path day, night; std::vector<fs::path> stills; };
    std::map<std::pair<fs::path, std::string>, Versions> byBase;

    for (const auto &file : files)
    {
        const auto [base, version] { SplitName(file) };
        auto &v { byBase[{ file.parent_path(), base }] };

        switch (version)
        {
        case Version::Day:   v.day = file; break;
        case Version::Night: v.night = file; break;
        default:                                  v.stills.push_back(file); break;
        }
    }

    std::vector<Wallpaper> out;

    for (const auto &[key, v] : byBase)
    {
        const std::string name { DisplayName(key.second) };

        if (!v.day.empty() && !v.night.empty())
            out.push_back({ name, v.day, v.night });
        else
        {
            // Alone: just a picture
            for (const auto &file : { v.day, v.night })
                if (!file.empty())
                    out.push_back({ name, file, {} });
        }

        for (const auto &file : v.stills)
            out.push_back({ DisplayName(file.stem().string()), file, {} });
    }

    std::sort(out.begin(), out.end(), Less);
    return out;
}

std::vector<Wallpaper> Wallpapers::System(const std::vector<fs::path> &dirs) noexcept
{
    std::vector<Wallpaper> out;
    std::set<std::string> seen;

    // backgrounds/ has a folder per desktop or distro (e.g. gnome/, fedora-workstation/)
    for (const auto &dir : dirs)
        for (auto &w : Scan(dir, 2))
            if (seen.insert(w.day.filename().string()).second)
                out.push_back(std::move(w));

    std::sort(out.begin(), out.end(), Less);
    return out;
}

static fs::path FoldersPath() noexcept
{
    return CZPaths::Config() / "cz-settings" / "wallpapers.conf";
}

std::vector<fs::path> Wallpapers::Folders() noexcept
{
    std::vector<fs::path> out;
    std::error_code ec;

    if (!fs::is_regular_file(FoldersPath(), ec))
        return out;

    auto ini { XDGINI::LoadFile(FoldersPath()) };

    if (!ini)
        return out;

    auto group { ini->find("Folders") };

    if (group == ini->end())
        return out;

    std::vector<std::pair<int, fs::path>> numbered;

    for (const auto &[key, dir] : group->second)
        if (int n { 0 }; std::from_chars(key.data(), key.data() + key.size(), n).ec == std::errc() && !dir.empty())
            numbered.emplace_back(n, dir);

    std::sort(numbered.begin(), numbered.end(), [](const auto &a, const auto &b){ return a.first < b.first; });

    for (auto &[n, dir] : numbered)
        out.push_back(std::move(dir));

    return out;
}

void Wallpapers::SaveFolders(const std::vector<fs::path> &folders) noexcept
{
    std::string text { "[Folders]\n" };

    for (size_t i = 0; i < folders.size(); i++)
        text += std::to_string(i) + "=" + folders[i].string() + "\n";

    CZFileUtils::Write(FoldersPath(), text);
}
