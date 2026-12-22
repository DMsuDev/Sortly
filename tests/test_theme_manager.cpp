// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/System.hpp"
#include "Sortly/Theme/ThemeManager.hpp"

#include <gtest/gtest.h>
#include <vigil/logging/log_system.h>

#include <filesystem>
#include <fstream>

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
