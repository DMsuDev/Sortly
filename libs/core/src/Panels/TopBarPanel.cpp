// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "TopBarPanel.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/UiKit.hpp"
#include "Sortly/Platform.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Shortcuts.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/ThemeManager.hpp"
#include "Sortly/Theme/UiTextures.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <sortrace/algorithms/registry.hpp>

#include <imgui.h>

#include <algorithm>
#include <array>
#include <string>

namespace Sortly {
namespace {

namespace palette = ui::palette;

// =============================================================================
//  Configuration
//  Sizes are unscaled; ui::scaled() is applied where they are used.
// =============================================================================
namespace layout {

// Menu bar
constexpr float kMenuPaddingY = 3.0f;

// Bar
constexpr float kBarMinHeight = 46.0f;
constexpr float kBarPaddingY  = 16.0f; // Space around the compact buttons.

// Brand (left)
constexpr float kBrandMargin  = 20.0f;
constexpr float kBadgeSize    = 34.0f;
constexpr float kBrandTextGap = 5.0f;
constexpr float kCaptionGap   = 1.0f;

// Logo (kBadgeSize remains the clickable area)
constexpr float kLogoSize       = 35.0f; // At rest.
constexpr float kLogoHoverScale = 1.13f; // Scale multiplier on hover (e.g., 1.13 = +13%)
constexpr int   kLogoAlpha      = 215;   // At rest; 255 on hover.
constexpr float kHoverSpeed     = 16.0f; // Exponential ease-out rate (1/s).

// View selector (center)
constexpr float kViewPaddingX = 14.0f;
constexpr float kViewPaddingY = 5.0f;
constexpr float kViewGap      = 2.0f;
constexpr float kTrackPadding = 3.0f;
constexpr float kViewRound    = 9.0f;
constexpr float kTrackRound   = 12.0f;

// Window controls (right)
constexpr float kControlWidth  = 34.0f;
constexpr float kControlGap    = 2.0f;
constexpr float kControlMargin = 10.0f;
constexpr float kDividerGap    = 10.0f;

} // namespace layout

namespace text {

constexpr const char* kTitle   = "Sortly";
constexpr const char* kCaption = "SORTING LAB  \xC2\xB7  VISUALIZER";

constexpr const char* kEnterFullscreen = "Fullscreen";
constexpr const char* kExitFullscreen  = "Exit fullscreen";

} // namespace text

struct ViewOption
{
    const char* label;
    const char* tooltip;
    ViewMode    mode;
};

// Add or reorder entries here; the selector adapts on its own.
constexpr auto kViewOptions = std::to_array<ViewOption>({
    { .label = ICON_SINGLE    "  Single",    .tooltip = "One algorithm, full size",    .mode = ViewMode::Single   },
    { .label = ICON_COLUMNS_2 "  Compare 2", .tooltip = "Two algorithms side by side", .mode = ViewMode::Compare2 },
    { .label = ICON_COLUMNS_3 "  Compare 3", .tooltip = "Three algorithms at once",    .mode = ViewMode::Compare3 },
    { .label = ICON_GRID      "  Compare 4", .tooltip = "Four algorithms in a grid",   .mode = ViewMode::Compare4 },
});

// =============================================================================
//  Helpers
// =============================================================================

// Tall enough for the controls whatever the font size.
[[nodiscard]] float barHeight()
{
    return std::max(ui::scaled(layout::kBarMinHeight),
                    ui::compactButtonHeight() + ui::scaled(layout::kBarPaddingY));
}

// Centers in the row below the menu bar, which the start position already accounts for.
[[nodiscard]] float centeredY(float height) { return ImGui::GetCursorStartPos().y + (barHeight() - height) * 0.5f; }

[[nodiscard]] float lineHeight(const auto& fontStyle)
{
    const ui::ScopedFont font(fontStyle);
    return ImGui::GetTextLineHeight();
}

// Eases a 0..1 value toward the hover state of the last item.
// Frame-rate independent; the state is stored per item ID.
[[nodiscard]] float hoverProgress(bool hovered)
{
    float* progress = ImGui::GetStateStorage()->GetFloatRef(ImGui::GetItemID(), 0.0f);

    // (exponential ease-out: 1 - e^(-k * dt))
    const float blend = 1.0f - std::exp(-layout::kHoverSpeed * ImGui::GetIO().DeltaTime);
    *progress = std::lerp(*progress, hovered ? 1.0f : 0.0f, blend);
    return *progress;
}

// Draws an icon glyph centered inside a rectangle, on top of the last item.
void drawCenteredIcon(const char* icon, ImVec2 min, ImVec2 max, ImU32 color, const auto& fontStyle)
{
    const ui::ScopedFont font(fontStyle);
    const ImVec2 size = ImGui::CalcTextSize(icon);
    const ImVec2 position((min.x + max.x - size.x) * 0.5f, (min.y + max.y - size.y) * 0.5f);
    ImGui::GetWindowDrawList()->AddText(position, color, icon);
}

// =============================================================================
//  Brand: logo badge (theme switch) and wordmark
// =============================================================================
void drawThemeBadge(UiState& state, ImVec2 position, float size)
{
    const bool canSwitch = ui::ThemeManager::getThemeCount() > 1;

    ImGui::SetCursorPos(position);
    ImGui::BeginDisabled(!canSwitch);
    if (ImGui::InvisibleButton("##ThemeSwitch", ImVec2(size, size)))
        state.post(AppCommand::NextTheme);
    ImGui::EndDisabled();

    const bool  hovered  = canSwitch && ImGui::IsItemHovered();
    const float progress = hoverProgress(hovered);

    if (hovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_ForTooltip))
        ui::setTooltip("%s", canSwitch ? "Switch theme" : "Only one theme available");

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();

    if (!ui::textures::Logo.valid())
    {
        drawCenteredIcon(ICON_CHART, min, max, palette::getColorU32(palette::Color::Accent),
                         ui::fonts::Title);
        return;
    }

    const ImVec2 center((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
    const float  scale = std::lerp(1.0f, layout::kLogoHoverScale, progress);
    const float  half  = 0.5f * ui::scaled(layout::kLogoSize * scale);
    const int    alpha =
        static_cast<int>(std::lerp(static_cast<float>(layout::kLogoAlpha), 255.0f, progress));

    ImGui::GetWindowDrawList()->AddImage(
        ui::textures::Logo.id(), ImVec2(center.x - half, center.y - half),
        ImVec2(center.x + half, center.y + half), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f),
        IM_COL32(255, 255, 255, alpha));
}

void drawWordmark(float x)
{
    const float titleHeight = lineHeight(ui::fonts::Title);
    const float gap         = ui::scaled(layout::kCaptionGap);
    const float y           = centeredY(titleHeight + gap + lineHeight(ui::fonts::Label));

    ImGui::SetCursorPos(ImVec2(x, y));
    {
        const ui::ScopedFont font(ui::fonts::Title);
        ImGui::TextUnformatted(text::kTitle);
    }

    ImGui::SetCursorPos(ImVec2(x, y + titleHeight + gap));
    const ui::ScopedFont font(ui::fonts::Label);
    ImGui::TextDisabled("%s", text::kCaption);
}

void drawBrand(UiState& state)
{
    const float size   = ui::scaled(layout::kBadgeSize);
    const float margin = ui::scaled(layout::kBrandMargin);

    drawThemeBadge(state, ImVec2(margin, centeredY(size)), size);
    drawWordmark(margin + size + ui::scaled(layout::kBrandTextGap));
}

// =============================================================================
//  View selector: segmented control on a rounded track
// =============================================================================

// Equal-width segments: the widest label decides, and bigger fonts grow them.
[[nodiscard]] ImVec2 segmentSize()
{
    ImVec2 size(0.0f, ui::compactButtonHeight());
    for (const ViewOption& option : kViewOptions)
    {
        const ImVec2 natural = ui::calculateButtonSize(option.label, ui::fonts::Body);
        size.x = std::max(size.x, natural.x);
        size.y = std::max(size.y, natural.y);
    }
    return size;
}

void drawViewButton(UiContext& ctx, const ViewOption& option, ImVec2 size)
{
    RunSettings& settings  = ctx.settings;
    const bool   active    = settings.view == option.mode;
    const bool   available = RunSettings::isViewAvailable(option.mode);

    bool pressed = false;
    {
        const ui::ScopedColor transparent(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f), !active);
        ImGui::BeginDisabled(!available);
        pressed = ui::iconButton(option.label, size,
                                 active ? ui::ButtonKind::Primary : ui::ButtonKind::Secondary,
                                 ui::fonts::Body);
        ImGui::EndDisabled();
    }

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_ForTooltip))
    {
        if (available)
            ui::setTooltip("%s", option.tooltip);
        else
            ui::setTooltip("Needs %zu algorithms; only %zu are implemented so far.",
                           slotCount(option.mode), sortrace::algorithms().size());
    }

    if (!pressed || active)
        return;

    settings.setView(option.mode);
    ctx.state.post(AppCommand::ResetAll);
}

void drawViewSelector(UiContext& ctx)
{
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ui::scaled(layout::kViewPaddingX, layout::kViewPaddingY));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, ui::scaled(layout::kViewRound));

    const ImVec2 size    = segmentSize();
    const float  gap     = ui::scaled(layout::kViewGap);
    const float  padding = ui::scaled(layout::kTrackPadding);
    const auto   count   = static_cast<float>(kViewOptions.size());
    const float  total   = size.x * count + gap * (count - 1.0f);

    ImGui::SetCursorPos(ImVec2((ImGui::GetWindowWidth() - total) * 0.5f, centeredY(size.y)));

    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImVec2(origin.x - padding, origin.y - padding),
        ImVec2(origin.x + total + padding, origin.y + size.y + padding),
        palette::getColorU32(palette::Color::Track), ui::scaled(layout::kTrackRound));

    for (std::size_t i = 0; i < kViewOptions.size(); ++i)
    {
        if (i > 0)
            ImGui::SameLine(0.0f, gap);
        drawViewButton(ctx, kViewOptions[i], size);
    }

    ImGui::PopStyleVar(2);
}

// =============================================================================
//  Window controls: [Fullscreen] | [minimize] [maximize] [close]
//  With an OS frame (Wayland) only the fullscreen pill is drawn.
// =============================================================================

// Flat, icon-only button.
[[nodiscard]] bool windowButton(const char* id, const char* tooltip, const char* icon,
                                float height, bool isClose = false)
{
    const ui::ScopedColor idle (ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    const ui::ScopedColor hover(ImGuiCol_ButtonHovered, palette::getColor(palette::Color::CloseHover), isClose);
    const ui::ScopedColor press(ImGuiCol_ButtonActive,  palette::getColor(palette::Color::CloseActive), isClose);

    const bool pressed     = ImGui::Button(id, ImVec2(ui::scaled(layout::kControlWidth), height));
    const bool highlighted = isClose && (ImGui::IsItemHovered() || ImGui::IsItemActive());
    const ImU32 color      = highlighted ? IM_COL32_WHITE : ImGui::GetColorU32(ImGuiCol_Text);

    drawCenteredIcon(icon, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), color, ui::fonts::Body);

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ui::setTooltip("%s", tooltip);

    return pressed;
}

void drawFullscreenPill(UiState& state, ImVec2 size)
{
    const bool fullscreen = Platform::isFullscreen();

    if (ui::pillButton("##Fullscreen", fullscreen ? text::kExitFullscreen : text::kEnterFullscreen,
                       fullscreen ? ICON_MINIMIZE_2 : ICON_FULLSCREEN,
                       palette::getColor(palette::Color::Accent), size))
        state.post(AppCommand::ToggleFullscreen);

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ui::setTooltip("%s (%s)", fullscreen ? "Leave fullscreen" : "Fill the whole screen",
                       ui::shortcutLabel(AppCommand::ToggleFullscreen));
}

void drawFrameButtons(UiState& state, float height)
{
    const float gap = ui::scaled(layout::kControlGap);

    if (windowButton("##Minimize", "Minimize", ICON_MINUS, height))
        state.post(AppCommand::Minimize);

    ImGui::SameLine(0.0f, gap);
    const bool maximized = Platform::isMaximized();
    if (windowButton("##Maximize", maximized ? "Restore" : "Maximize",
                     maximized ? ICON_RESTORE : ICON_MAXIMIZE, height))
        state.post(AppCommand::ToggleMaximize);

    ImGui::SameLine(0.0f, gap);
    if (windowButton("##Close", "Close", ICON_X, height, true))
        state.post(AppCommand::Exit);
}

void drawWindowControls(UiState& state)
{
    const bool hasFullscreen = Platform::canToggleFullscreen();
    const bool hasButtons    = !Platform::hasNativeFrame();

    if (!hasFullscreen && !hasButtons)
        return;

    const float height  = ui::compactButtonHeight();
    const float divider = ui::scaled(layout::kDividerGap);

    // Sized for the longer label, so the group never shifts when the label changes.
    const float pillWidth =
        hasFullscreen ? ui::pillButtonWidth(text::kExitFullscreen, ICON_MINIMIZE_2) : 0.0f;
    const float buttonsWidth =
        hasButtons ? ui::scaled(layout::kControlWidth) * 3.0f + ui::scaled(layout::kControlGap) * 2.0f : 0.0f;
    const float dividerWidth = (hasFullscreen && hasButtons) ? divider * 2.0f + 1_scaled : 0.0f;
    const float total        = pillWidth + dividerWidth + buttonsWidth;

    ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - ui::scaled(layout::kControlMargin) - total,
                               centeredY(height)));

    if (hasFullscreen)
        drawFullscreenPill(state, ImVec2(pillWidth, height));

    if (hasFullscreen && hasButtons)
    {
        ImGui::SameLine(0.0f, divider);
        ui::verticalDivider(height);
        ImGui::SameLine(0.0f, divider);
    }

    if (hasButtons)
        drawFrameButtons(state, height);
}

// =============================================================================
//  Menu bar
// =============================================================================
void menuItem(UiState& state, const char* label, AppCommand command, bool checked)
{
    if (ImGui::MenuItem(label, ui::shortcutLabel(command), checked))
        state.post(command);
}

void drawMenuBar(UiContext& ctx)
{
    if (!ImGui::BeginMenuBar())
        return;

    if (ImGui::BeginMenu("View"))
    {
        if (Platform::canToggleFullscreen())
            menuItem(ctx.state, ICON_FULLSCREEN "  Fullscreen", AppCommand::ToggleFullscreen, Platform::isFullscreen());
        menuItem(ctx.state, ICON_ACTIVITY "  Smooth bar motion", AppCommand::ToggleSmoothMotion,
                 ctx.settings.smoothMotion);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Themes"))
    {
        const std::string& current = ui::ThemeManager::getCurrentThemeName();
        for (const std::string& name : ui::ThemeManager::getThemeNames())
            if (ImGui::MenuItem(name.c_str(), nullptr, name == current))
                ctx.state.post(AppCommand::ApplyTheme, name);
        ImGui::EndMenu();
    }

    ImGui::EndMenuBar();
}

// Free space in the bar moves the window; double click maximizes it.
// With an OS frame, the OS handles both.
void handleWindowDrag(UiState& state)
{
    if (Platform::hasNativeFrame() || !ImGui::IsWindowHovered() || ImGui::IsAnyItemHovered() ||
        !ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        return;

    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        state.post(AppCommand::ToggleMaximize);
    else
        Platform::beginWindowDrag();
}

} // namespace

void TopBarPanel::draw(UiContext& ctx)
{
    // A short menu bar on top, then the identity row. Its height and its items follow this padding.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(ImGui::GetStyle().FramePadding.x, ui::scaled(layout::kMenuPaddingY)));
    const float height = ImGui::GetFrameHeight() + barHeight();
    {
        // A child with a menu bar gets vertical window padding; the rows below assume none.
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        const ui::ScopedColor clear(ImGuiCol_MenuBarBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::BeginChild("TopBar", ImVec2(0.0f, height), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar);
        ImGui::PopStyleVar();
    }
    drawMenuBar(ctx);
    ImGui::PopStyleVar();

    drawBrand(ctx.state);
    drawViewSelector(ctx);
    drawWindowControls(ctx.state);
    handleWindowDrag(ctx.state);

    ImGui::EndChild();
}

} // namespace Sortly
