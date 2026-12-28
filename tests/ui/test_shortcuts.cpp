// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Shortcuts.hpp"

#include <imgui.h>

#include <gtest/gtest.h>

#include <initializer_list>
#include <set>
#include <utility>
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
    EXPECT_EQ(press({ ImGuiKey_R }), std::vector<AppCommand>{ AppCommand::Stop });
}

TEST_F(ShortcutsTest, BLAndHPickTheChartView)
{
    for (const auto& [key, command] : { std::pair{ ImGuiKey_B, AppCommand::ShowBars },
                                        std::pair{ ImGuiKey_L, AppCommand::ShowLines },
                                        std::pair{ ImGuiKey_H, AppCommand::ShowHeatmap }, })
    {
        EXPECT_EQ(press({ key }), std::vector<AppCommand>{ command });
        ImGui::GetIO().AddKeyEvent(key, false);
        frame();
    }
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

TEST_F(ShortcutsTest, EscapeClosesTheOpenSection)
{
    m_State.section = ui::Section::Results;

    const std::vector<AppCommand> posted = press({ ImGuiKey_Escape });
    ASSERT_EQ(posted, std::vector<AppCommand>{ AppCommand::ClosePanel });
    EXPECT_TRUE(m_State.applyPanelCommand(posted.front()));
    EXPECT_EQ(m_State.section, ui::Section::None);
}

TEST_F(ShortcutsTest, ZShowsAndHidesTheSideColumn)
{
    EXPECT_TRUE(m_State.applyPanelCommand(AppCommand::TogglePanel));
    EXPECT_FALSE(m_State.sidebarOpen);
    EXPECT_TRUE(m_State.applyPanelCommand(AppCommand::TogglePanel));
    EXPECT_TRUE(m_State.sidebarOpen);
    EXPECT_EQ(m_State.section, ui::Section::None);
}

TEST_F(ShortcutsTest, ZReopensTheLastSectionOfANarrowWindow)
{
    m_State.compact = true;
    m_State.toggleSection(ui::Section::Appearance);
    m_State.closeSection();

    const std::vector<AppCommand> posted = press({ ImGuiKey_Z });
    ASSERT_EQ(posted, std::vector<AppCommand>{ AppCommand::TogglePanel });

    EXPECT_TRUE(m_State.applyPanelCommand(posted.front()));
    EXPECT_EQ(m_State.section, ui::Section::Appearance);
    EXPECT_TRUE(m_State.applyPanelCommand(posted.front()));
    EXPECT_EQ(m_State.section, ui::Section::None);
}

TEST_F(ShortcutsTest, TheConsoleKeyClosesADetachedConsole)
{
    m_State.console.detached = true;

    EXPECT_TRUE(m_State.applyPanelCommand(AppCommand::ToggleConsole));
    EXPECT_FALSE(m_State.console.detached);
    EXPECT_EQ(m_State.section, ui::Section::None);

    EXPECT_TRUE(m_State.applyPanelCommand(AppCommand::ToggleConsole));
    EXPECT_EQ(m_State.section, ui::Section::Console);
    EXPECT_FALSE(m_State.applyPanelCommand(AppCommand::Stop));
}

TEST_F(ShortcutsTest, EscapeIsLeftToAnOpenPopup)
{
    // Like the app: shortcuts are read first, then the popup is drawn.
    const auto popupFrame = [this] {
        ImGui::NewFrame();
        ui::postShortcuts(m_State);
        ImGui::Begin("Test");
        if (ImGui::GetFrameCount() == 2)
            ImGui::OpenPopup("##popup");
        if (ImGui::BeginPopup("##popup"))
        {
            ImGui::TextUnformatted("Open");
            ImGui::EndPopup();
        }
        ImGui::End();
        ImGui::Render();
    };
    popupFrame();
    popupFrame();
    m_State.queue.clear();

    ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, true);
    popupFrame();

    EXPECT_TRUE(m_State.queue.empty());
}

TEST_F(ShortcutsTest, CtrlGraveTogglesTheConsole)
{
    EXPECT_EQ(press({ ImGuiMod_Ctrl, ImGuiKey_GraveAccent }),
              std::vector<AppCommand>{ AppCommand::ToggleConsole });
}

TEST_F(ShortcutsTest, EveryShortcutSaysWhatItDoes)
{
    for (const ui::KeyBinding& binding : ui::keyBindings())
        EXPECT_STRNE(binding.action, "") << binding.label;
}
