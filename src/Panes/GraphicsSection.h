#ifndef GRAPHICSSECTION_H
#define GRAPHICSSECTION_H

#include <Backend/Graphics.h>
#include <CZ/AK/Nodes/AKContainer.h>
#include <CZ/AK/Nodes/AKFormSection.h>
#include <CZ/AK/Nodes/AKFormRow.h>
#include <CZ/AK/Nodes/AKRoundSolidColor.h>
#include <CZ/AK/Nodes/AKSwitch.h>
#include <CZ/AK/Nodes/AKButton.h>
#include <CZ/AK/Nodes/AKText.h>
#include <CZ/AK/Nodes/AKFontIcon.h>
#include <CZ/Marco/Nodes/MPopUpButton.h>
#include <string>
#include <vector>
#include <memory>

/**
 * @brief A warning: an orange outline with a warning icon and the text, both orange too.
 *
 * Inside a row that wraps (see AllowNotice() in GraphicsSection.cpp) it takes a line of its own, below
 * the row's label and control. Hidden while its text is empty. Text doesn't wrap: break long ones
 * with '\n'. Each line is cut with an ellipsis ("…") if the notice is narrower.
 */
class Notice final : public CZ::AKRoundSolidColor
{
public:
    Notice(CZ::AKNode *parent = nullptr) noexcept;

    /// Shows it with @p text (lines separated by '\n'), or hides it if empty.
    void setText(const std::string &text) noexcept;

    /// The outline and the icon's (AKTheme::SystemOrange; the text uses the adaptive one)
    static constexpr SkColor OrangeColor { 0xFFFF8D28 };

    CZ::AKFontIcon icon { "warning", 16, this };

    /// One truncating text per line (AKText truncation is single line)
    CZ::AKContainer lines { YGFlexDirectionColumn, false, this };

private:
    std::vector<std::unique_ptr<CZ::AKText>> m_lines;
};

/**
 * @brief Displays > Graphics: the GPU Crystals renders with, the graphics API, the screens'
 *        buffering, direct scanout of fullscreen windows, the DRM API and how the cursor is moved.
 *        Below, whether apps share their graphics assets (cz-asset-broker) and how much memory it saves.
 *
 * Saved to GraphicsSettings right away, applied by Crystals when the session starts: a notice asks
 * to log out and back in while the saved settings differ from the ones the session runs with.
 */
class GraphicsSection final : public CZ::AKContainer
{
public:
    GraphicsSection(CZ::AKNode *parent = nullptr) noexcept;

    /// Reads them again (the file may have been edited meanwhile).
    void load() noexcept;

    /// The graphics API dropdown's entries, in order, and what's stored for each
    static constexpr const char *GraphicsAPIs[] { "auto", "gl", "vk", "raster" };

    CZ::AKFormSection section { "Graphics", this };

    CZ::AKFormRow gpuRow { "Graphics card", &section.card };
    CZ::MPopUpButton gpu { {}, &gpuRow.trailing };
    Notice gpuNotice { &gpuRow };

    CZ::AKFormRow gapiRow { "Graphics API", &section.card };
    CZ::MPopUpButton gapi { { "Automatic", "OpenGL", "Vulkan", "Raster (CPU)" }, &gapiRow.trailing };
    Notice gapiNotice { &gapiRow };

    CZ::AKFormRow bufferingRow { "Buffering", &section.card };
    CZ::MPopUpButton buffering { { "Double", "Triple" }, &bufferingRow.trailing };

    CZ::AKFormRow scanoutRow { "Direct scanout", &section.card };
    CZ::AKSwitch scanout { true, &scanoutRow.trailing };

    CZ::AKFormRow apiRow { "DRM API", &section.card };
    CZ::MPopUpButton api { { "Atomic", "Legacy" }, &apiRow.trailing };
    Notice apiNotice { &apiRow };

    CZ::AKFormRow cursorRow { "Legacy cursor updates", &section.card };
    CZ::AKSwitch cursor { true, &cursorRow.trailing };

    /// "Log out and back in to apply these changes": below the section's title, only while the saved
    /// settings differ from the session's
    Notice restartNotice { this };

    /// Whether apps share icons, window shadows, wallpapers… through the cz-asset-broker service
    /// (see ABCore::Enabled()), and how much memory it saves
    CZ::AKFormSection sharingSection { "Shared Assets", this };
    Notice sharingNotice { this };

    CZ::AKFormRow sharingRow { "Share graphics assets", &sharingSection.card };
    CZ::AKSwitch sharing { true, &sharingRow.trailing };

    CZ::AKFormRow savedRow { "Memory saved", &sharingSection.card };
    CZ::AKButton check { "Check", &savedRow.trailing };

private:
    void save() noexcept;
    void update() noexcept;
    void updateSharing() noexcept;
    void checkSaved() noexcept;

    GraphicsSettings m_settings;

    // The card dropdown's entries after "Automatic": what's stored for each (PCI address, or DRM node)
    struct GPUEntry
    {
        std::string id;
        bool isDefault;
    };
    std::vector<GPUEntry> m_gpus;
    std::string m_defaultName;
};

#endif // GRAPHICSSECTION_H
