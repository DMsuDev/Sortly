// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/ToolWindow.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Layout/Metrics.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTextures.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <algorithm>
#include <string>

namespace Sortly::ui {

namespace {

// Unscaled sizes.
constexpr float kMinWidth    = 320.0f;
constexpr float kMinHeight   = 200.0f;
constexpr float kMargin      = 16.0f; // Kept free around a window that floats inside the main one.
constexpr float kLogoX       = 10.0f;
constexpr float kLogoSize    = 18.0f;
constexpr float kLogoGap     = 8.0f;
constexpr float kBodyPadding = 12.0f;

[[nodiscard]] bool canLeaveTheMainWindow()
{
    return (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) != 0;
}

// Logo and title, with the window buttons flush with the corner as in the main header.
void drawHeader(const char* title, bool& open, UiState& state)
{
    const float  height = scaled(layout::kToolHeaderHeight);
    const ImVec2 origin = ImGui::GetWindowPos();
    const float  width  = ImGui::GetWindowWidth();
    ImDrawList*  draw   = ImGui::GetWindowDrawList();

    draw->AddRectFilled(origin, ImVec2(origin.x + width, origin.y + height),
                        toU32(palette::withAlpha(palette::getColor(palette::Color::Clear), layout::kHeaderShade)));

    float textX = origin.x + scaled(kLogoX);
    if (textures::Logo.valid())
    {
        const float  size = scaled(kLogoSize);
        const ImVec2 min(textX, origin.y + (height - size) * 0.5f);
        draw->AddImage(textures::Logo.id(), min, ImVec2(min.x + size, min.y + size));
        textX += size + scaled(kLogoGap);
    }

    {
        const ScopedFont font(fonts::Label);
        draw->AddText(ImVec2(textX, origin.y + (height - ImGui::GetFontSize()) * 0.5f),
                      ImGui::GetColorU32(ImGuiCol_Text), title);
    }

    // Only a window of its own can be minimized.
    const bool   ownWindow = ImGui::GetWindowViewport() != ImGui::GetMainViewport();
    const ImVec2 button(scaled(layout::kWindowButtonWidth), height);
    ImGui::SetCursorScreenPos(ImVec2(origin.x + width - button.x * (ownWindow ? 2.0f : 1.0f), origin.y));

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);
    if (ownWindow)
    {
        if (windowButton("##Minimize", "Minimize", ICON_MINUS, button))
            state.post(AppCommand::MinimizeWindow, std::to_string(ImGui::GetWindowViewport()->ID));
        ImGui::SameLine(0.0f, 0.0f);
    }
    if (windowButton("##Close", "Close", ICON_X, button, true))
        open = false;
    ImGui::PopStyleVar();

    draw->AddLine(ImVec2(origin.x, origin.y + height), ImVec2(origin.x + width, origin.y + height),
                  palette::getColorU32(palette::Color::Border));
    ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + height + 1.0f));
}

} // namespace

ToolWindow::ToolWindow(const char* title, bool& open, ImVec2 designSize, UiState& state)
{
    const ImGuiViewport* main = ImGui::GetMainViewport();

    // Never merged into the main window: it can also go behind it.
    ImGuiWindowClass windowClass;
    windowClass.ViewportFlagsOverrideSet = ImGuiViewportFlags_NoAutoMerge;
    ImGui::SetNextWindowClass(&windowClass);

    ImVec2 size = scaled(designSize.x, designSize.y);
    if (!canLeaveTheMainWindow())
    {
        size.x = std::max(1.0f, std::min(size.x, main->Size.x - scaled(kMargin)));
        size.y = std::max(1.0f, std::min(size.y, main->Size.y - scaled(kMargin)));
    }
    ImGui::SetNextWindowSize(size, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(main->GetCenter(), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));

    {
        const ScopedColor border(ImGuiCol_Border, palette::getColor(palette::Color::Border));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, scaled(kMinWidth, kMinHeight));
        m_Visible = ImGui::Begin(title, &open,
                                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
                                     ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar(4);
    }
    if (!m_Visible)
        return;

    // Where the system frames a window of its own, its bar already has the title and the buttons.
    const ImGuiViewport* viewport = ImGui::GetWindowViewport();
    if (viewport == main || (viewport->Flags & ImGuiViewportFlags_NoDecoration) != 0)
        drawHeader(title, open, state);

    // The content scrolls under the header, never with it.
    const ScopedColor clear(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, scaled(kBodyPadding, kBodyPadding));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
    ImGui::BeginChild("##Body", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleVar(3);
    m_Body = true;
}

ToolWindow::~ToolWindow()
{
    if (m_Body)
        ImGui::EndChild();
    ImGui::End();
}

} // namespace Sortly::ui
