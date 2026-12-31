#include <Backend/Keyboard.h>
#include <CZ/Core/CZLog.h>
#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Core/Utils/CZStringUtils.h>
#include <systemd/sd-bus.h>
#include <algorithm>
#include <cstring>

using namespace CZ;

static constexpr const char *XkbRules { "/usr/share/X11/xkb/rules/evdev.xml" };
static constexpr const char *UPower { "org.freedesktop.UPower" };
static constexpr const char *KbdPath { "/org/freedesktop/UPower/KbdBacklight" };
static constexpr const char *KbdIface { "org.freedesktop.UPower.KbdBacklight" };

KeyboardSettings KeyboardSettings::Load() noexcept
{
    KeyboardSettings s { CZConfigKeyboard::Load() };

    if (s.sources.empty())
        s.sources = SystemSources();

    if (s.sources.empty())
        s.sources.push_back({ "us", "" });

    return s;
}

/* ---------------------------------------- XkbCatalog ---------------------------------------- */

static std::string XmlText(const std::string &s) noexcept
{
    std::string out;

    for (size_t i = 0; i < s.size(); i++)
    {
        if (s[i] == '&')
        {
            static const std::pair<const char*, char> entities[] {
                { "&amp;", '&' }, { "&lt;", '<' }, { "&gt;", '>' }, { "&quot;", '"' }, { "&apos;", '\'' } };
            bool found { false };

            for (const auto &[entity, c] : entities)
                if (s.compare(i, strlen(entity), entity) == 0)
                {
                    out += c;
                    i += strlen(entity) - 1;
                    found = true;
                    break;
                }

            if (found)
                continue;
        }

        out += s[i];
    }

    return out;
}

// The text of the first <tag>…</tag> in [from, to), empty if none
static std::string Tag(const std::string &xml, const char *tag, size_t from, size_t to) noexcept
{
    const std::string open { std::string("<") + tag + ">" }, close { std::string("</") + tag + ">" };
    const auto b { xml.find(open, from) };

    if (b == std::string::npos || b >= to)
        return {};

    const auto e { xml.find(close, b) };

    if (e == std::string::npos || e > to)
        return {};

    return XmlText(CZStringUtils::Trim(xml.substr(b + open.size(), e - b - open.size())));
}

const std::vector<XkbCatalog::Entry> &XkbCatalog::Entries() noexcept
{
    static const std::vector<Entry> entries { []{
        std::vector<Entry> list;
        const std::string xml { CZFileUtils::Read(XkbRules).value_or("") };

        // Only the layouts (not the models or options)
        const auto listBegin { xml.find("<layoutList>") };
        const auto listEnd { xml.find("</layoutList>") };

        if (listBegin == std::string::npos || listEnd == std::string::npos)
            return list;

        size_t pos { listBegin };

        while ((pos = xml.find("<layout>", pos)) != std::string::npos && pos < listEnd)
        {
            const auto end { xml.find("</layout>", pos) };

            if (end == std::string::npos)
                break;

            // The layout's own configItem comes before its variants
            const auto variantsAt { std::min(xml.find("<variantList>", pos), end) };
            const std::string name { Tag(xml, "name", pos, variantsAt) };
            const std::string description { Tag(xml, "description", pos, variantsAt) };

            if (!name.empty())
                list.push_back({ { name, "" }, description.empty() ? name : description });

            size_t v { variantsAt };

            while ((v = xml.find("<variant>", v)) != std::string::npos && v < end)
            {
                const auto vEnd { xml.find("</variant>", v) };

                if (vEnd == std::string::npos || vEnd > end)
                    break;

                const std::string vName { Tag(xml, "name", v, vEnd) };
                const std::string vDescription { Tag(xml, "description", v, vEnd) };

                if (!name.empty() && !vName.empty())
                    list.push_back({ { name, vName }, vDescription.empty() ? name + " (" + vName + ")" : vDescription });

                v = vEnd;
            }

            pos = end;
        }

        std::sort(list.begin(), list.end(), [](const Entry &a, const Entry &b){ return a.name < b.name; });
        return list;
    }() };

    return entries;
}

std::string XkbCatalog::Name(const InputSource &source) noexcept
{
    for (const auto &e : Entries())
        if (e.source == source)
            return e.name;

    return source.variant.empty() ? source.layout : source.layout + " (" + source.variant + ")";
}

/* ------------------------------------- KeyboardBacklight ------------------------------------- */

KeyboardBacklight::KeyboardBacklight() noexcept
{
    m_worker.run([this](sd_bus *bus) -> std::function<void()> {
        Int32 max { 0 }, brightness { 0 };

        if (bus)
        {
            sd_bus_message *reply {};

            if (sd_bus_call_method(bus, UPower, KbdPath, KbdIface, "GetMaxBrightness", nullptr, &reply, "") >= 0)
            {
                sd_bus_message_read(reply, "i", &max);
                reply = sd_bus_message_unref(reply);
            }

            if (max > 0 && sd_bus_call_method(bus, UPower, KbdPath, KbdIface, "GetBrightness", nullptr, &reply, "") >= 0)
            {
                sd_bus_message_read(reply, "i", &brightness);
                sd_bus_message_unref(reply);
            }
        }

        return [this, max, brightness]{
            m_max = max;
            m_brightness = brightness;
            onChanged.notify();
        };
    });

    // Changed elsewhere (e.g. a brightness key, or Crystals turning it off after inactivity)
    m_system = CZBus::GetOrMakeSystem();

    if (m_system)
    {
        sd_bus_match_signal_async(m_system->bus(), &m_match, UPower, KbdPath, KbdIface, "BrightnessChanged",
            [](sd_bus_message *m, void *data, sd_bus_error *) -> int {
                Int32 value { 0 };

                if (sd_bus_message_read(m, "i", &value) >= 0)
                {
                    auto *self { static_cast<KeyboardBacklight*>(data) };

                    if (self->m_brightness != value)
                    {
                        self->m_brightness = value;
                        self->onChanged.notify();
                    }
                }

                return 0;
            }, nullptr, this);

        sd_bus_flush(m_system->bus());
    }
}

KeyboardBacklight::~KeyboardBacklight() noexcept
{
    sd_bus_slot_unref(m_match);
}

void KeyboardBacklight::setBrightness(Int32 brightness) noexcept
{
    brightness = std::clamp(brightness, 0, m_max);

    if (!available() || brightness == m_brightness)
        return;

    m_brightness = brightness;

    m_worker.run([brightness](sd_bus *bus) -> std::function<void()> {
        if (bus && sd_bus_call_method(bus, UPower, KbdPath, KbdIface, "SetBrightness", nullptr, nullptr, "i", brightness) < 0)
            CZLog(CZWarning, CZLN, "Couldn't set the keyboard brightness (UPower)");

        return {};
    });
}
