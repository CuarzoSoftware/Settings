#include <CZ/Core/Utils/CZConfigFile.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Core/Utils/CZPaths.h>
#include <CZ/Settings/CZConfigGraphics.h>
#include <format>

using namespace CZ;

std::filesystem::path CZConfigGraphics::AppliedPath() noexcept
{
    const auto runtime { CZPaths::Runtime() };
    return runtime.empty() ? runtime : runtime / "cz-crystals" / "graphics.conf";
}

std::filesystem::path CZConfigGraphics::FilePath() noexcept
{
    return CZConfigFile::Path("cz-crystals", "graphics.conf");
}

CZConfigGraphics CZConfigGraphics::Load(const std::filesystem::path &path) noexcept
{
    CZConfigGraphics s;

    CZConfigFile::Read(path, [&s](std::string_view, std::string_view key, const std::string &value) {
        if (key == "MainGPU")
            s.mainGPU = value.empty() ? "auto" : value;
        else if (key == "GraphicsAPI")
            s.graphicsAPI = value == "gl" || value == "vk" || value == "raster" ? value : "auto";
        else if (key == "Buffering")
            s.buffering = CZConfigFile::Number(value, 2, 3, s.buffering);
        else if (key == "DirectScanout")
            s.directScanout = CZConfigFile::Bool(value);
        else if (key == "DRMAPI")
            s.legacyAPI = value == "legacy";
        else if (key == "LegacyCursor")
            s.legacyCursor = CZConfigFile::Bool(value);
    });

    return s;
}

bool CZConfigGraphics::save(const std::filesystem::path &path) const noexcept
{
    return !path.empty() && CZFileUtils::Write(path,
        "# Written by System Settings (Displays > Graphics), applied by Crystals when the session starts\n"
        "[Graphics]\n"
        "MainGPU=" + mainGPU + "\n"
        "GraphicsAPI=" + graphicsAPI + "\n"
        "Buffering=" + std::format("{}", buffering) + "\n"
        "DirectScanout=" + CZConfigFile::Text(directScanout) + "\n"
        "DRMAPI=" + std::string(legacyAPI ? "legacy" : "atomic") + "\n"
        "LegacyCursor=" + CZConfigFile::Text(legacyCursor) + "\n");
}
