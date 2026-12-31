#include <Backend/DisplaySettings.h>
#include <CZ/Marco/Extensions/MOutputHead.h>
#include <CZ/Core/Utils/CZStringUtils.h>

using namespace CZ;

// As Crystals' OutputConfig: section names can't hold these
static std::string Clean(const std::string &text) noexcept
{
    std::string s { CZStringUtils::Trim(text) };

    for (char &c : s)
        if (c == '[' || c == ']' || c == '/' || c == '+' || c == '\n' || c == '=')
            c = '_';

    return s;
}

std::string DisplaySettings::Id(const MOutputHead &head) noexcept
{
    std::string id { Clean(head.props().make) };

    for (const auto &part : { head.props().model, head.props().serialNumber })
        if (const std::string p { Clean(part) }; !p.empty())
            id += (id.empty() ? "" : " ") + p;

    return id.empty() ? "Connector " + Clean(head.props().name) : id;
}

bool DisplaySettings::oversamplingEnabled(const MOutputHead &head) const noexcept
{
    return oversampled(Id(head));
}

void DisplaySettings::setOversampling(const MOutputHead &head, bool enabled) noexcept
{
    oversampling[Id(head)] = enabled;
}
