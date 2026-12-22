// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Theme/ThemeManager.hpp"

#include <gtest/gtest.h>
#include <vigil/logging/log_system.h>

#include <filesystem>
#include <fstream>

using namespace Sortly::ui;

namespace {

class ThemeManagerTest : public ::testing::Test
{
protected:
    // ThemeManager logs, and Vigil asserts in Debug when it is not initialized.
    static void SetUpTestSuite() { vigil::LogSystem::Init({ .Main = { .Name = "SortlyTests" } }); }
    static void TearDownTestSuite() { vigil::LogSystem::Shutdown(); }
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
