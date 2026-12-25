// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/System.hpp"
#include "Sortly/Theme/BuiltinThemes.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/ThemeManager.hpp"

#include <gtest/gtest.h>
#include <implot.h>
#include <vigil/logging/log_system.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

using namespace Sortly;
using namespace Sortly::ui;

namespace {

class ThemeManagerTest : public ::testing::Test
{
protected:
    // ThemeManager logs, and Vigil asserts in Debug when it is not initialized.
    static void SetUpTestSuite() { vigil::LogSystem::Init({ .Main = { .Name = "SortlyTests" } }); }
    static void TearDownTestSuite() { vigil::LogSystem::Shutdown(); }

    // One fake color and one fake size stand in for a UI library. "Plain" sets nothing.
    void SetUp() override
    {
        m_Color = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
        m_Pad   = 4.0f;

        ThemeManager::clearHandlers();
        ThemeManager::addThemeHandler("Test", { { "ink", 0u } },
                                      [this](std::uint32_t) { return m_Color; },
                                      [this](std::uint32_t, ImVec4 color) { m_Color = color; });
        ThemeManager::addStyleHandler("Test", { { "Pad", { .value = &m_Pad, .min = 0.0f, .max = 100.0f, .needsScaling = true } } });
        ThemeManager::addTheme(R"({"name":"Plain"})");
        ThemeManager::addTheme(R"({"name":"TestA","colors":{"Test":{"ink":"#000000"}},"styles":{"Test":{"Pad":10}}})");
        ThemeManager::addTheme(R"({"name":"TestB","colors":{"Test":{"ink":"#FFFFFF"}},"styles":{"Test":{"Pad":20}}})");
        ThemeManager::changeTheme("TestA");
    }

    void TearDown() override
    {
        System::impl::setGlobalScale(1.0f);
        ThemeManager::clearHandlers();
    }

    ImVec4 m_Color;
    float  m_Pad = 0.0f;
};

/// The real palette handlers with the themes that ship, for as long as it lives.
struct BuiltInThemes
{
    static constexpr std::array kNames{ "Dark", "Light", "Nord Dark", "Nord Light", "Sage Light" };

    BuiltInThemes()
    {
        ImGui::CreateContext();
        ImPlot::CreateContext();
        registerThemeHandlers();
        for (const std::string_view theme : kBuiltinThemes)
            ThemeManager::addBuiltInTheme(std::string(theme));
    }
    ~BuiltInThemes()
    {
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }
    BuiltInThemes(const BuiltInThemes&)            = delete;
    BuiltInThemes& operator=(const BuiltInThemes&) = delete;
};

// WCAG contrast, from the relative luminance of two opaque colors.
[[nodiscard]] float luminance(const ImVec4& color)
{
    const auto linear = [](float channel) {
        return channel <= 0.04045f ? channel / 12.92f : std::pow((channel + 0.055f) / 1.055f, 2.4f);
    };
    return 0.2126f * linear(color.x) + 0.7152f * linear(color.y) + 0.0722f * linear(color.z);
}

[[nodiscard]] float contrast(const ImVec4& a, const ImVec4& b)
{
    const float one = luminance(a);
    const float two = luminance(b);
    return (std::max(one, two) + 0.05f) / (std::min(one, two) + 0.05f);
}

} // namespace

TEST_F(ThemeManagerTest, LoadsThemesFromAFolderOutsideTheAnsiCodePage)
{
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / fs::path(u8"sortly-\u30c6\u30b9\u30c8");
    fs::create_directories(dir);
    std::ofstream(dir / fs::path(u8"\u30c6.json")) << R"({"name":"TestUnicode"})";
    std::ofstream(dir / fs::path(u8"\u30b9.json")) << "not json";

    std::size_t loaded = 0;
    EXPECT_NO_THROW(loaded = ThemeManager::loadDirectory(dir));
    EXPECT_EQ(loaded, 1u);
    fs::remove_all(dir);
}

TEST_F(ThemeManagerTest, EachThemeStartsFromTheNativeValues)
{
    System::impl::setGlobalScale(2.0f);
    ThemeManager::changeTheme("Plain");
    EXPECT_FLOAT_EQ(m_Color.x, 0.5f);
    EXPECT_FLOAT_EQ(m_Pad, 8.0f);
}

TEST_F(ThemeManagerTest, RequestedThemeFadesIn)
{
    ThemeManager::requestChange("TestB");
    ThemeManager::update(0.016f);
    EXPECT_FLOAT_EQ(m_Pad, 10.0f); // Still the old values on the first frame.
    ThemeManager::update(0.09f);
    EXPECT_GT(m_Pad, 10.0f);
    EXPECT_LT(m_Pad, 20.0f);
    ThemeManager::update(1.0f);
    EXPECT_FLOAT_EQ(m_Pad, 20.0f);
    EXPECT_FLOAT_EQ(m_Color.x, 1.0f);
}

TEST_F(ThemeManagerTest, ReapplyingDuringAFadeKeepsTheNewScale)
{
    ThemeManager::requestChange("TestB");
    ThemeManager::update(0.016f);
    ThemeManager::update(0.016f);
    System::impl::setGlobalScale(2.0f);
    ThemeManager::reapplyCurrentTheme();
    ThemeManager::update(1.0f);
    EXPECT_FLOAT_EQ(m_Pad, 40.0f);
}

TEST_F(ThemeManagerTest, UnknownThemeChangesNothing)
{
    ThemeManager::requestChange("Missing");
    ThemeManager::update(0.016f);
    ThemeManager::update(1.0f);
    EXPECT_EQ(ThemeManager::getCurrentThemeName(), "TestA");
    EXPECT_FLOAT_EQ(m_Pad, 10.0f);
}

TEST_F(ThemeManagerTest, UnknownThemeDoesNotStopARunningFade)
{
    ThemeManager::requestChange("TestB");
    ThemeManager::update(0.016f);
    ThemeManager::requestChange("Missing");
    ThemeManager::update(0.016f);
    ThemeManager::update(1.0f);
    EXPECT_FLOAT_EQ(m_Pad, 20.0f);
}

TEST_F(ThemeManagerTest, ExportStoresSizesUnscaled)
{
    System::impl::setGlobalScale(2.0f);
    ThemeManager::changeTheme("TestB");

    const auto theme = ThemeManager::exportCurrentTheme("Copy");
    EXPECT_FLOAT_EQ(theme["styles"]["Test"]["Pad"].get<float>(), 20.0f);
    EXPECT_EQ(theme["colors"]["Test"]["ink"], "#FFFFFFFF");
}

namespace {

// A folder of its own for each test, removed afterwards.
class ThemeImportTest : public ThemeManagerTest
{
protected:
    void SetUp() override
    {
        ThemeManagerTest::SetUp();
        m_Folder = std::filesystem::temp_directory_path() /
                   (std::string("sortly-import-") + ::testing::UnitTest::GetInstance()->current_test_info()->name());
        std::filesystem::remove_all(m_Folder);
    }

    void TearDown() override
    {
        std::filesystem::remove_all(m_Folder);
        ThemeManagerTest::TearDown();
    }

    [[nodiscard]] std::optional<ThemeError> errorOf(const std::string& content) const
    {
        const auto result = ThemeManager::importTheme(content, m_Folder);
        return result ? std::nullopt : std::optional(result.error());
    }

    std::filesystem::path m_Folder;
};

} // namespace

TEST_F(ThemeImportTest, SavesTheFileUnderTheThemeName)
{
    const std::string content = R"({"name":"Sea Green","colors":{"Test":{"ink":"#00FF00"}}})";

    const auto result = ThemeManager::importTheme(content, m_Folder);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->name, "Sea Green");
    EXPECT_TRUE(result->saved);
    std::ifstream file(m_Folder / "Sea Green.json", std::ios::binary);
    EXPECT_EQ(std::string(std::istreambuf_iterator<char>(file), {}), content);
    EXPECT_TRUE(ThemeManager::changeTheme("Sea Green"));
    EXPECT_FLOAT_EQ(m_Color.y, 1.0f);
}

TEST_F(ThemeImportTest, WithoutAFolderTheThemeLastsTheSession)
{
    const auto result = ThemeManager::importTheme(R"({"name":"Passing"})", std::nullopt);

    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(result->saved);
    EXPECT_TRUE(ThemeManager::changeTheme("Passing"));
}

TEST_F(ThemeImportTest, RejectsWhatCannotBeRead)
{
    EXPECT_EQ(errorOf(""), ThemeError::Unreadable);
    EXPECT_EQ(errorOf(std::string(ThemeManager::kMaxThemeBytes + 1, ' ')), ThemeError::Unreadable);
}

TEST_F(ThemeImportTest, RejectsWhatIsNotATheme)
{
    EXPECT_EQ(errorOf("not json"), ThemeError::NotATheme);
    EXPECT_EQ(errorOf("[]"), ThemeError::NotATheme);
    EXPECT_EQ(errorOf("{}"), ThemeError::NotATheme);
    EXPECT_EQ(errorOf(R"({"name":7})"), ThemeError::NotATheme);
}

TEST_F(ThemeImportTest, RejectsNamesThatCannotBeAFileName)
{
    EXPECT_EQ(errorOf(R"({"name":""})"), ThemeError::BadName);
    EXPECT_EQ(errorOf(R"({"name":"../up"})"), ThemeError::BadName);
    EXPECT_EQ(errorOf(R"({"name":"a:b"})"), ThemeError::BadName);
    EXPECT_EQ(errorOf(R"({"name":"tab\there"})"), ThemeError::BadName);
    EXPECT_EQ(errorOf("{\"name\":\"" + std::string(41, 'x') + "\"}"), ThemeError::BadName);
    EXPECT_FALSE(std::filesystem::exists(m_Folder)); // Nothing was written.
}

TEST_F(ThemeImportTest, BuiltInThemesCannotBeReplaced)
{
    ThemeManager::addBuiltInTheme(R"({"name":"Shipped","colors":{"Test":{"ink":"#000000"}}})");

    EXPECT_EQ(errorOf(R"({"name":"Shipped","colors":{"Test":{"ink":"#FFFFFF"}}})"), ThemeError::BuiltIn);

    ThemeManager::changeTheme("Shipped");
    EXPECT_FLOAT_EQ(m_Color.x, 0.0f);
}

TEST_F(ThemeImportTest, RejectsABaseThatIsMissingOrLoops)
{
    EXPECT_EQ(errorOf(R"({"name":"Orphan","base":"Nobody"})"), ThemeError::MissingBase);
    EXPECT_EQ(errorOf(R"({"name":"Self","base":"Self"})"), ThemeError::MissingBase);
    EXPECT_EQ(errorOf(R"({"name":"Odd","base":3})"), ThemeError::MissingBase);

    ASSERT_TRUE(ThemeManager::importTheme(R"({"name":"Parent"})", m_Folder).has_value());
    ASSERT_TRUE(ThemeManager::importTheme(R"({"name":"Child","base":"Parent"})", m_Folder).has_value());
    EXPECT_EQ(errorOf(R"({"name":"Parent","base":"Child"})"), ThemeError::MissingBase);
}

TEST(HeatColorTest, RunsThroughTheThreeColorsAndKeepsGettingLighter)
{
    const auto expectColor = [](const ImVec4& actual, palette::Color expected) {
        const ImVec4& color = palette::getColor(expected);
        EXPECT_FLOAT_EQ(actual.x, color.x);
        EXPECT_FLOAT_EQ(actual.y, color.y);
        EXPECT_FLOAT_EQ(actual.z, color.z);
    };
    expectColor(palette::heatColor(0.0f), palette::Color::HeatLow);
    expectColor(palette::heatColor(0.5f), palette::Color::HeatMid);
    expectColor(palette::heatColor(1.0f), palette::Color::HeatHigh);
    expectColor(palette::heatColor(-1.0f), palette::Color::HeatLow);
    expectColor(palette::heatColor(2.0f), palette::Color::HeatHigh);

    // The order of the values has to read even without telling the hues apart.
    const auto lightness = [](const ImVec4& color) { return 0.2126f * color.x + 0.7152f * color.y + 0.0722f * color.z; };
    for (int step = 1; step <= 20; ++step)
        EXPECT_GT(lightness(palette::heatColor(static_cast<float>(step) / 20.0f)),
                  lightness(palette::heatColor(static_cast<float>(step - 1) / 20.0f)));
}

TEST_F(ThemeManagerTest, EveryBuiltInThemeKeepsTheHeatmapReadable)
{
    const BuiltInThemes themes;
    for (const char* name : BuiltInThemes::kNames)
    {
        SCOPED_TRACE(name);
        ASSERT_TRUE(ThemeManager::changeTheme(name));
        const ImVec4& clear = palette::getColor(palette::Color::Clear); // Behind the cells.

        EXPECT_GE(contrast(palette::heatColor(1.0f), clear), 2.0f);
        EXPECT_GT(luminance(palette::heatColor(0.5f)), luminance(palette::heatColor(0.0f)));
        EXPECT_GT(luminance(palette::heatColor(1.0f)), luminance(palette::heatColor(0.5f)));
    }
}

TEST_F(ThemeManagerTest, EveryBuiltInThemeKeepsTextReadable)
{
    using palette::Color;
    const BuiltInThemes themes;
    for (const char* name : BuiltInThemes::kNames)
    {
        SCOPED_TRACE(name);
        ASSERT_TRUE(ThemeManager::changeTheme(name));
        const ImVec4& surface = palette::getColor(Color::Surface);

        for (const Color color : { Color::TextBright, Color::Muted, Color::TextDim })
            EXPECT_GE(contrast(palette::getColor(color), surface), 4.5f) << palette::getColorName(color);
        // What is written straight on the background.
        EXPECT_GE(contrast(palette::getColor(Color::Muted), palette::getColor(Color::Clear)), 4.5f);
    }
}

TEST_F(ThemeManagerTest, EveryBuiltInThemeKeepsTheBarsVisible)
{
    using palette::Color;
    const BuiltInThemes themes;
    for (const char* name : BuiltInThemes::kNames)
    {
        SCOPED_TRACE(name);
        ASSERT_TRUE(ThemeManager::changeTheme(name));
        const ImVec4& card  = palette::getColor(Color::Surface);
        const ImVec4& clear = palette::getColor(Color::Clear);
        // A plot is the background color at 80% over its card.
        const ImVec4 plot(card.x + (clear.x - card.x) * 0.8f, card.y + (clear.y - card.y) * 0.8f,
                          card.z + (clear.z - card.z) * 0.8f, 1.0f);

        for (const Color color : { Color::BarIdle, Color::Slot0, Color::Slot1, Color::Slot2, Color::Slot3 })
            EXPECT_GE(contrast(palette::getColor(color), plot), 3.0f) << palette::getColorName(color);
    }
}

TEST_F(ThemeManagerTest, AnImportedAccentIsNotMixedWithAnotherThemes)
{
    using palette::Color;
    const BuiltInThemes themes;
    ASSERT_TRUE(ThemeManager::importTheme(R"({"name":"Mine","base":"Dark","colors":{"sortly":{"accent":"#FF0000"}}})",
                                          std::nullopt)
                    .has_value());

    ASSERT_TRUE(ThemeManager::changeTheme("Mine"));
    EXPECT_FLOAT_EQ(palette::getColor(Color::AccentEnd).x, 1.0f); // Not the blue of Dark.
    EXPECT_FLOAT_EQ(palette::getColor(Color::AccentEnd).z, 0.0f);

    ASSERT_TRUE(ThemeManager::changeTheme("Light")); // A theme that names both keeps its own.
    EXPECT_FLOAT_EQ(palette::getColor(Color::AccentEnd).z, 210.0f / 255.0f);
}
