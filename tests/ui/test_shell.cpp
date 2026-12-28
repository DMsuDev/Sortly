// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "../../libs/ui/src/Panels/Shell.hpp"

#include "Sortly/Layout/Metrics.hpp"
#include "Sortly/Menu/Sections.hpp"
#include "Sortly/SessionManager.hpp"
#include "Sortly/Shortcuts.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>
#include <imgui_internal.h>
#include <implot.h>
#include <vigil/logging/log_system.h>

#include <gtest/gtest.h>

#include <cstring>
#include <memory>

using namespace Sortly;

namespace {

/// Stands for the top bar, which needs a platform window.
class EmptyPanel final : public IPanel
{
public:
    void draw(UiContext& /*ctx*/) override {}
};

class ShellTest : public ::testing::Test
{
protected:
    // Sessions log, and Vigil asserts in Debug when it is not initialized.
    static void SetUpTestSuite() { vigil::LogSystem::Init({ .Main = { .Name = "SortlyTests" } }); }
    static void TearDownTestSuite() { vigil::LogSystem::Shutdown(); }

    void SetUp() override
    {
        ImGui::CreateContext();
        ImPlot::CreateContext();
        ImGuiIO& io    = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = ImVec2(1280.0f, 720.0f);
        unsigned char* pixels = nullptr;
        int width  = 0;
        int height = 0;
        ui::fonts::Body = ui::fonts::Label = ui::fonts::Heading = io.Fonts->AddFontDefault();
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

        m_Settings.smoothMotion = false; // Windows are in their place at once.
        m_Run.requestStart(m_Settings);
        do
            m_Run.update(0.0f);
        while (m_Run.computing());
        m_Shell = std::make_unique<Shell>(std::make_unique<EmptyPanel>());
    }

    void TearDown() override
    {
        m_Shell.reset();
        ui::fonts::Body = ui::fonts::Label = ui::fonts::Heading = nullptr;
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }

    // As the application does: keys first, then the interface.
    void frame()
    {
        UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State };
        ImGui::NewFrame();
        ui::postShortcuts(m_State);
        for (const Command& command : m_State.queue)
            (void)m_State.applyPanelCommand(command.id);
        m_State.queue.clear();
        m_Shell->draw(ctx, false);
        ImGui::Render();
    }

    void frames(int count = 4)
    {
        for (int i = 0; i < count; ++i)
            frame();
    }

    void mouse(float x, float y)
    {
        ImGui::GetIO().AddMousePosEvent(x, y);
        frames(2);
    }

    void button(bool down)
    {
        ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Left, down);
        frames(2);
    }

    void click(float x, float y)
    {
        mouse(x, y);
        button(true);
        button(false);
    }

    void open(ui::Section section)
    {
        m_State.toggleSection(section);
        frames();
    }

    /// The window called @p name, if it is on screen.
    [[nodiscard]] static ImGuiWindow* window(const char* name)
    {
        ImGuiWindow* found = ImGui::FindWindowByName(name);
        return found != nullptr && found->WasActive ? found : nullptr;
    }

    /// The first child window on screen whose generated name has @p part.
    [[nodiscard]] static ImGuiWindow* child(const char* part)
    {
        for (ImGuiWindow* found : ImGui::GetCurrentContext()->Windows)
            if (found->WasActive && std::strstr(found->Name, part) != nullptr)
                return found;
        return nullptr;
    }

    SessionManager m_Sessions;
    RunSettings    m_Settings;
    RunController  m_Run{ [this](SortAlgorithmType type, const RunSettings& settings) {
        return m_Sessions.createSession(type, datasetConfig(settings.elementCount));
    } };
    RunVisuals             m_Visuals;
    UiState                m_State;
    std::unique_ptr<Shell> m_Shell;
};

} // namespace

TEST_F(ShellTest, TheRailOpensAndClosesASection)
{
    frames();
    const ImGuiWindow* rail = child("##Rail");
    ASSERT_NE(rail, nullptr);
    const float x = rail->Pos.x + rail->Size.x * 0.5f;
    const float y = rail->Pos.y + 34.0f; // Its first button.

    click(x, y);
    EXPECT_EQ(m_State.section, ui::Section::Results);

    click(x, y);
    EXPECT_EQ(m_State.section, ui::Section::None);
}

TEST_F(ShellTest, TheToolsSitAtTheFootOfTheRail)
{
    frames();
    const ImGuiWindow* rail = child("##Rail");
    ASSERT_NE(rail, nullptr);

    click(rail->Pos.x + rail->Size.x * 0.5f, rail->Pos.y + rail->Size.y - 36.0f);

    EXPECT_EQ(m_State.section, ui::Section::About); // The last one, with no "More" in the way.
    EXPECT_EQ(m_State.railShown, 5u); // All but the algorithms, which the column lists.
}

TEST_F(ShellTest, AShortRailPutsTheRestBehindMore)
{
    ImGui::GetIO().DisplaySize = ImVec2(1000.0f, 500.0f);
    m_State.sidebarOpen = false;
    frames();
    const ImGuiWindow* rail = child("##Rail");
    ASSERT_NE(rail, nullptr);

    click(rail->Pos.x + rail->Size.x * 0.5f, rail->Pos.y + rail->Size.y - 36.0f);

    EXPECT_EQ(m_State.section, ui::Section::Menu);
    EXPECT_EQ(m_State.railShown, 4u);
}

TEST_F(ShellTest, MoreClosesOnceEverythingFitsOnTheRail)
{
    ImGui::GetIO().DisplaySize = ImVec2(1000.0f, 500.0f);
    m_State.sidebarOpen = false;
    open(ui::Section::Menu);
    ASSERT_EQ(m_State.section, ui::Section::Menu);

    ImGui::GetIO().DisplaySize = ImVec2(1280.0f, 720.0f);
    frames();

    EXPECT_EQ(m_State.section, ui::Section::None);
}

TEST_F(ShellTest, TheRailRunsDownTheWholeLeftEdge)
{
    frames();
    const ImGuiWindow* rail = child("##Rail");
    const ImGuiWindow* dock = child("##Dock");
    ASSERT_NE(rail, nullptr);
    ASSERT_NE(dock, nullptr);

    EXPECT_FLOAT_EQ(rail->Pos.x, 0.0f);
    EXPECT_FLOAT_EQ(rail->Pos.y, ui::layout::kTopBarHeight);
    EXPECT_FLOAT_EQ(rail->Size.y, 720.0f - ui::layout::kTopBarHeight);
    EXPECT_GT(dock->Pos.x, rail->Pos.x + rail->Size.x); // The playback bar starts after it.
}

TEST_F(ShellTest, AWindowKeepsApartFromTheRail)
{
    open(ui::Section::Appearance);
    const ImGuiWindow* rail = child("##Rail");
    ASSERT_NE(rail, nullptr);
    ASSERT_NE(window("##Sections"), nullptr);

    EXPECT_GE(window("##Sections")->Pos.x, rail->Pos.x + rail->Size.x + 8.0f);
}

TEST_F(ShellTest, PressingTheCardsClosesIt)
{
    open(ui::Section::Results);
    ASSERT_NE(window("##Sections"), nullptr);

    click(900.0f, 300.0f);

    EXPECT_EQ(m_State.section, ui::Section::None);
}

TEST_F(ShellTest, ReleasingADragOverTheCardsKeepsTheWindowOpen)
{
    open(ui::Section::Results);

    const ImGuiWindow* page = window("##Sections");
    ASSERT_NE(page, nullptr);
    mouse(page->Pos.x + 20.0f, page->Pos.y + 20.0f); // Inside the window.
    button(true);
    mouse(900.0f, 300.0f);
    button(false);

    EXPECT_EQ(m_State.section, ui::Section::Results);
}

TEST_F(ShellTest, UsingThePlaybackBarKeepsItOpen)
{
    open(ui::Section::Results);
    const ImGuiWindow* dock = child("##Dock");
    ASSERT_NE(dock, nullptr);

    click(dock->Pos.x + dock->Size.x * 0.4f, dock->Pos.y + dock->Size.y * 0.5f);

    EXPECT_EQ(m_State.section, ui::Section::Results);
}

TEST_F(ShellTest, ChoosingFromADropdownKeepsTheWindowOpen)
{
    open(ui::Section::Appearance);
    const ImGuiWindow* page = child("##Page");
    ASSERT_NE(page, nullptr);
    ImGui::ActivateItemByID(ImHashStr("##Theme", 0, page->ID));
    frames();
    ASSERT_FALSE(ImGui::GetCurrentContext()->OpenPopupStack.empty());

    ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, true);
    frames(2);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, false);
    frames(2);
    EXPECT_EQ(m_State.section, ui::Section::Appearance); // The key was for the dropdown.

    if (ImGui::GetCurrentContext()->OpenPopupStack.empty())
    {
        ImGui::ActivateItemByID(ImHashStr("##Theme", 0, page->ID));
        frames();
    }
    click(900.0f, 300.0f); // Outside the dropdown, over the cards: it only closes the dropdown.

    EXPECT_TRUE(ImGui::GetCurrentContext()->OpenPopupStack.empty());
    EXPECT_EQ(m_State.section, ui::Section::Appearance);
}

TEST_F(ShellTest, ResizingKeepsTheSectionOpen)
{
    open(ui::Section::Results);
    ASSERT_NE(window("##Sections"), nullptr);
    EXPECT_LT(window("##Sections")->Size.x, 400.0f);

    ImGui::GetIO().DisplaySize = ImVec2(390.0f, 700.0f);
    frames();

    EXPECT_EQ(m_State.section, ui::Section::Results);
    ASSERT_NE(window("##Sections"), nullptr);
    EXPECT_FLOAT_EQ(window("##Sections")->Size.x, 390.0f); // Now a sheet across the window.
}

TEST_F(ShellTest, TheSideColumnStandsBetweenTheRailAndTheCards)
{
    frames();
    const ImGuiWindow* rail   = child("##Rail");
    const ImGuiWindow* column = child("##Sidebar");
    ASSERT_NE(rail, nullptr);
    ASSERT_NE(column, nullptr);

    EXPECT_FLOAT_EQ(column->Size.x, ui::layout::kSidebarWidth);
    EXPECT_GT(column->Pos.x, rail->Pos.x + rail->Size.x);
    EXPECT_EQ(m_State.railShown, 5u);
}

TEST_F(ShellTest, TheShadeOfTheColumnShowsThroughItsParts)
{
    ImGui::GetStyle().Colors[ImGuiCol_ChildBg] = ImVec4(1.0f, 0.0f, 0.0f, 1.0f); // Easy to tell apart.
    frames();

    int parts = 0;
    for (const ImGuiWindow* found : ImGui::GetCurrentContext()->Windows)
    {
        if (!found->WasActive || std::strstr(found->Name, "##Sidebar") == nullptr)
            continue;
        ++parts;
        for (const ImDrawVert& vertex : found->DrawList->VtxBuffer)
            ASSERT_NE(vertex.col, IM_COL32(255, 0, 0, 255)) << found->Name;
    }
    EXPECT_GE(parts, 3); // The column, the list and the array settings.
}

TEST_F(ShellTest, ClosingTheColumnGivesAlgorithmsBackToTheRail)
{
    m_State.sidebarOpen = false;
    frames();

    EXPECT_EQ(child("##Sidebar"), nullptr);
    EXPECT_EQ(m_State.railShown, 6u);
}

TEST_F(ShellTest, ANarrowWindowHasNoColumn)
{
    ImGui::GetIO().DisplaySize = ImVec2(390.0f, 700.0f);
    frames();

    EXPECT_EQ(child("##Sidebar"), nullptr);
    EXPECT_TRUE(m_State.compact);
}

TEST_F(ShellTest, AnAlgorithmsWindowClosesWhenTheColumnShows)
{
    ImGui::GetIO().DisplaySize = ImVec2(390.0f, 700.0f);
    open(ui::Section::Algorithms);
    ASSERT_EQ(m_State.section, ui::Section::Algorithms);

    ImGui::GetIO().DisplaySize = ImVec2(1280.0f, 720.0f);
    frames();

    EXPECT_EQ(m_State.section, ui::Section::None);
}

TEST_F(ShellTest, AShortWindowKeepsNewArrayInView)
{
    ImGui::GetIO().DisplaySize = ImVec2(1000.0f, 500.0f);
    frames();
    const ImGuiWindow* column = child("##Sidebar");
    const ImGuiWindow* array  = child("##ArraySettings");
    ASSERT_NE(column, nullptr);
    ASSERT_NE(array, nullptr);

    EXPECT_LE(array->Pos.y + array->Size.y, column->Pos.y + column->Size.y);
    EXPECT_GE(array->ContentSize.y, 1.0f);
    EXPECT_LE(array->ContentSize.y, array->Size.y); // Nothing of it is scrolled away.
}

TEST_F(ShellTest, PlaybackSettingsCloseWhenTheyFitInTheBar)
{
    ImGui::GetIO().DisplaySize = ImVec2(390.0f, 700.0f); // Speed and size are folded.
    open(ui::Section::Playback);
    EXPECT_EQ(m_State.section, ui::Section::Playback);
    EXPECT_NE(window("##Playback"), nullptr);
    EXPECT_EQ(window("##Sections"), nullptr); // It has a window of its own.

    ImGui::GetIO().DisplaySize = ImVec2(1280.0f, 720.0f);
    frames();

    EXPECT_EQ(m_State.section, ui::Section::None);
}
