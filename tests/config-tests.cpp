#include <CZ/Core/Utils/CZFileUtils.h>
#include <CZ/Settings/CZConfigAccessibility.h>
#include <CZ/Settings/CZConfigDisplays.h>
#include <CZ/Settings/CZConfigGraphics.h>
#include <CZ/Settings/CZConfigInputMethod.h>
#include <CZ/Settings/CZConfigKeyboard.h>
#include <CZ/Settings/CZConfigLockScreen.h>
#include <CZ/Settings/CZConfigMouse.h>
#include <CZ/Settings/CZConfigSound.h>
#include <CZ/Settings/CZConfigTablet.h>
#include <CZ/Settings/CZConfigTrackpad.h>
#include <CZ/Settings/CZConfigWindows.h>
#include <climits>
#include <cstdlib>
#include <gtest/gtest.h>

using namespace CZ;

// A folder that's removed at the end
struct TempDir
{
    TempDir()
    {
        std::string name { std::filesystem::temp_directory_path() / "cz-settings-test-XXXXXX" };
        path = mkdtemp(name.data());
    }

    ~TempDir() { std::filesystem::remove_all(path); }
    std::filesystem::path path;
};

/* What's saved is what's loaded, and the defaults without a file */

template<class T> static void RoundTrip(const T &settings)
{
    TempDir dir;
    const auto path { dir.path / "sub" / "x.conf" };
    EXPECT_EQ(T::Load(path), T());
    ASSERT_TRUE(settings.save(path));
    EXPECT_EQ(T::Load(path), settings);
    EXPECT_NE(settings, T());
    ASSERT_TRUE(T().save(path));
    EXPECT_EQ(T::Load(path), T());
}

TEST(Config, RoundTrip)
{
    RoundTrip(CZConfigAccessibility { true, CZConfigAccessibility::Modifier::Alt, true, true, false });
    RoundTrip(CZConfigAccessibility { true, CZConfigAccessibility::Modifier::Control, false, false, true });
    RoundTrip(CZConfigDisplays { { { "Dell U2720Q", false }, { "Connector DP-1", true } } });
    RoundTrip(CZConfigGraphics { "0000:01:00.0", "vk", 2, false, true, false });
    RoundTrip(CZConfigInputMethod { "custom", "ibus-daemon --panel=x -d" });
    RoundTrip(CZConfigLockScreen { 300 });
    RoundTrip(CZConfigLockScreen { CZConfigLockScreen::Never });
    RoundTrip(CZConfigMouse { -0.3, false, 250, 1.75 });
    RoundTrip(CZConfigSound { "complete", "alsa_output.pci", 0.25f, true, false, false });
    RoundTrip(CZConfigTrackpad { 0.5, CZConfigTrackpad::SecondaryClick::BottomRight, true, false, true, false, false, false, false });
    RoundTrip(CZConfigWindows { false, false, false, false, true });

    CZConfigKeyboard keyboard;
    keyboard.repeatRate = 0;
    keyboard.repeatDelay = 200;
    keyboard.backlightTimeout = 30;
    keyboard.sources = { { "latam", "" }, { "us", "intl" }, { "es", "" } };
    RoundTrip(keyboard);

    CZConfigTablet tablet;
    tablet.display = "DP-1";
    tablet.keepProportions = true;
    tablet.tipFeel = -0.4;
    tablet.lowerButton = { CZConfigTablet::Action::Keys, { 29, 44 } };
    tablet.upperButton = { CZConfigTablet::Action::None, {} };
    tablet.padButtons[0] = { CZConfigTablet::Action::Launchpad, {} };
    tablet.padButtons[7] = { CZConfigTablet::Action::Keys, { 1 } };
    RoundTrip(tablet);
}

// The files are the same as always: other programs read some of them
TEST(Config, Format)
{
    TempDir dir;
    const auto path { dir.path / "mouse.conf" };
    ASSERT_TRUE((CZConfigMouse { 0.3, false, 250, 1. }.save(path)));
    EXPECT_EQ(CZFileUtils::Read(path), "# Written by System Settings (Mouse), applied by Crystals and the apps\n[Mouse]\nTrackingSpeed=0.3\nNaturalScrolling=false\nDoubleClickMs=250\nScrollSpeed=1\n");

    ASSERT_TRUE((CZConfigDisplays { { { "a", false } } }.save(path)));
    EXPECT_EQ(CZFileUtils::Read(path), "# Written by System Settings (Displays), applied by Crystals right away\n[Oversampling]\na=false\n");
}

TEST(Config, WrongValues)
{
    TempDir dir;
    const auto path { dir.path / "x.conf" };

    CZFileUtils::Write(path, "[Mouse]\nTrackingSpeed=9\nDoubleClickMs=1\nScrollSpeed=fast\n");
    const auto mouse { CZConfigMouse::Load(path) };
    EXPECT_DOUBLE_EQ(mouse.trackingSpeed, 1.);
    EXPECT_EQ(mouse.doubleClickMs, 100);
    EXPECT_DOUBLE_EQ(mouse.scrollSpeed, 1.);

    CZFileUtils::Write(path, "RequirePasswordAfter=-5\n");
    EXPECT_EQ(CZConfigLockScreen::Load(path).requirePasswordAfter, 0);
    CZFileUtils::Write(path, "RequirePasswordAfter=5 min\n");
    EXPECT_EQ(CZConfigLockScreen::Load(path).requirePasswordAfter, 0);
    CZFileUtils::Write(path, "RequirePasswordAfter=99999999999\n");
    EXPECT_EQ(CZConfigLockScreen::Load(path).requirePasswordAfter, INT_MAX);

    // Clicks aren't for the pad, wrong keys are skipped, and unknown actions leave the default
    CZFileUtils::Write(path, "LowerButton=Jump\nUpperButton=Keys 0 29 999 x 44 1 2 3 4 5 6 7\nPadButton1=RightClick\nPadButton0=None\nPadButtonX=None\n");
    const auto tablet { CZConfigTablet::Load(path) };
    EXPECT_EQ(tablet.lowerButton.type, CZConfigTablet::Action::RightClick);
    EXPECT_EQ(tablet.upperButton.keys, (std::vector<UInt32> { 29, 44, 1, 2, 3, 4, 5, 6 }));
    ASSERT_EQ(tablet.padButtons.size(), 1u);
    EXPECT_EQ(tablet.padButtons.at(0).type, CZConfigTablet::Action::App);
}

TEST(Config, SystemKeyboard)
{
    TempDir dir;
    const auto path { dir.path / "00-keyboard.conf" };
    EXPECT_TRUE(CZConfigKeyboard::SystemSources(path).empty());
    CZFileUtils::Write(path, "Section \"InputClass\"\n    Option \"XkbLayout\" \"latam,us\"\n    Option \"XkbVariant\" \",intl\"\nEndSection\n");
    EXPECT_EQ(CZConfigKeyboard::SystemSources(path), (std::vector<CZConfigKeyboard::Source> { { "latam", "" }, { "us", "intl" } }));
}

TEST(Config, Paths)
{
    TempDir dir;
    setenv("XDG_CONFIG_HOME", dir.path.c_str(), 1);
    EXPECT_EQ(CZConfigMouse::FilePath(), dir.path / "cz-crystals" / "mouse.conf");
    EXPECT_EQ(CZConfigInputMethod::FilePath(), dir.path / "cz-text-input" / "settings.conf");

    // Apps read what's saved
    CZConfigMouse mouse;
    mouse.doubleClickMs = 777;
    ASSERT_TRUE(mouse.save());
    EXPECT_EQ(CZConfigMouse::Load().doubleClickMs, 777);
}

// Not gtest_main's: libcz-skia exports a main() too, and may be found first
int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
