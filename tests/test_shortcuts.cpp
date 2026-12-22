// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Shortcuts.hpp"

#include <imgui.h>

#include <gtest/gtest.h>

#include <initializer_list>
#include <set>
#include <vector>

using namespace Sortly;

namespace {

class ShortcutsTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ImGui::CreateContext();
        ImGuiIO& io    = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = ImVec2(1280.0f, 720.0f);
        io.ConfigInputTrickleEventQueue = false; // Modifier and key arrive in the same frame.
        unsigned char* pixels = nullptr;
        int width  = 0;
        int height = 0;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
        frame(); // A route is granted from the frame after it is first asked for.
    }

    void TearDown() override { ImGui::DestroyContext(); }

    std::vector<AppCommand> frame()
    {
        ImGui::NewFrame();
        ui::postShortcuts(m_State);
        ImGui::Render();

        std::vector<AppCommand> posted;
        posted.reserve(m_State.queue.size());
        for (const Command& command : m_State.queue)
            posted.push_back(command.id);
        m_State.queue.clear();
        return posted;
    }

    std::vector<AppCommand> press(std::initializer_list<ImGuiKey> keys)
    {
        for (const ImGuiKey key : keys)
            ImGui::GetIO().AddKeyEvent(key, true);
        return frame();
    }

    UiState m_State;
};

} // namespace

TEST_F(ShortcutsTest, APlainKeyPostsItsCommand)
{
    EXPECT_EQ(press({ ImGuiKey_R }), std::vector<AppCommand>{ AppCommand::ResetAll });
}

TEST_F(ShortcutsTest, AnExtraModifierIsNotTheShortcut)
{
    EXPECT_TRUE(press({ ImGuiMod_Ctrl, ImGuiKey_R }).empty());
}

TEST_F(ShortcutsTest, EachKeyIsBoundOnce)
{
    std::set<ImGuiKeyChord> chords;
    for (const ui::KeyBinding& binding : ui::keyBindings())
        EXPECT_TRUE(chords.insert(binding.chord).second) << binding.label;
}
