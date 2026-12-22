// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "TopBarPanel.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Menu.hpp"
#include "Sortly/Kit/UiKit.hpp"
#include "Sortly/Layout/Metrics.hpp"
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
#include <cmath>
#include <string>
#include <vector>

namespace Sortly {
namespace {

namespace palette = ui::palette;

// =============================================================================
//  Configuration
//  Sizes are unscaled; ui::scaled() is applied where they are used.
// =============================================================================
namespace layout {

// Single row of a compact window
constexpr float kCompactMargin       = 10.0f;
constexpr float kCompactGap          = 8.0f;
constexpr float kCompactViewPaddingX = 10.0f;
constexpr float kCompactMenuWidth    = 34.0f;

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

// Right side
constexpr float kWindowButtonWidth = 44.0f; // Flush with the corner, as tall as the menu row.
constexpr float kActionMargin      = 16.0f;
constexpr float kActionGap         = 14.0f; // Between the preview switch and the pill.
constexpr float kMenuRowShade      = 0.55f; // Darkens the menu row over the header.

} // namespace layout

namespace text {

constexpr const char* kTitle   = "Sortly";
constexpr const char* kCaption = "SORTING LAB  \xC2\xB7  VISUALIZER";

constexpr const char* kPreview         = "Preview";
constexpr const char* kEnterFullscreen = "Fullscreen";
constexpr const char* kExitFullscreen  = "Exit fullscreen";

} // namespace text

struct ViewOption
{
    const char* label;
    const char* shortLabel; // When the long ones do not fit between the brand and the actions.
    const char* digit;      // In a compact window.
    const char* tooltip;
    ViewMode    mode;
};

// Add or reorder entries here; the selector adapts on its own.
constexpr auto kViewOptions = std::to_array<ViewOption>({
    { .label = ICON_SINGLE    "  Single",    .shortLabel = ICON_SINGLE    "  1", .digit = "1", .tooltip = "One algorithm, full size",    .mode = ViewMode::Single   },
    { .label = ICON_COLUMNS_2 "  Compare 2", .shortLabel = ICON_COLUMNS_2 "  2", .digit = "2", .tooltip = "Two algorithms side by side", .mode = ViewMode::Compare2 },
    { .label = ICON_COLUMNS_3 "  Compare 3", .shortLabel = ICON_COLUMNS_3 "  3", .digit = "3", .tooltip = "Three algorithms at once",    .mode = ViewMode::Compare3 },
    { .label = ICON_GRID      "  Compare 4", .shortLabel = ICON_GRID      "  4", .digit = "4", .tooltip = "Four algorithms in a grid",   .mode = ViewMode::Compare4 },
});

// =============================================================================
//  Helpers
// =============================================================================

[[nodiscard]] float menuRowHeight() { return ui::scaled(ui::layout::kMenuRowHeight); }
[[nodiscard]] float identityRowHeight() { return ui::scaled(ui::layout::kIdentityRowHeight); }

[[nodiscard]] float compactRowHeight() { return ui::scaled(ui::layout::kCompactHeaderHeight); }

// Centers in the row below the menu bar, which the start position already accounts for.
[[nodiscard]] float centeredY(float height, float rowHeight = identityRowHeight())
{
    return ImGui::GetCursorStartPos().y + (rowHeight - height) * 0.5f;
}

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

void drawWordmark(float x, bool caption)
{
    const float titleHeight = lineHeight(ui::fonts::Title);
    const float gap         = ui::scaled(layout::kCaptionGap);
    const float y           = centeredY(caption ? titleHeight + gap + lineHeight(ui::fonts::Label) : titleHeight);

    ImGui::SetCursorPos(ImVec2(x, y));
    {
        const ui::ScopedFont font(ui::fonts::Title);
        ImGui::TextUnformatted(text::kTitle);
    }

    if (!caption)
        return;

    ImGui::SetCursorPos(ImVec2(x, y + titleHeight + gap));
    const ui::ScopedFont font(ui::fonts::Label);
    ImGui::TextDisabled("%s", text::kCaption);
}

[[nodiscard]] float textWidth(const char* label, ImFont* font)
{
    const ui::ScopedFont scoped(font);
    return ImGui::CalcTextSize(label).x;
}

// Right edge of the brand, with or without the caption under the name.
[[nodiscard]] float brandEnd(bool caption)
{
    const float words = std::max(textWidth(text::kTitle, ui::fonts::Title),
                                 caption ? textWidth(text::kCaption, ui::fonts::Label) : 0.0f);
    return ui::scaled(layout::kBrandMargin + layout::kBadgeSize + layout::kBrandTextGap) + words;
}

void drawBrand(UiState& state, bool caption)
{
    const float size   = ui::scaled(layout::kBadgeSize);
    const float margin = ui::scaled(layout::kBrandMargin);

    drawThemeBadge(state, ImVec2(margin, centeredY(size)), size);
    drawWordmark(margin + size + ui::scaled(layout::kBrandTextGap), caption);
}

// =============================================================================
//  View selector: segmented control on a rounded track
// =============================================================================

// Equal-width segments: the widest label decides, and bigger fonts grow them.
[[nodiscard]] ImVec2 segmentSize(const char* ViewOption::*label)
{
    ImVec2 size(0.0f, ui::compactButtonHeight());
    for (const ViewOption& option : kViewOptions)
    {
        const ImVec2 natural = ui::calculateButtonSize(option.*label, ui::fonts::Body);
        size.x = std::max(size.x, natural.x);
        size.y = std::max(size.y, natural.y);
    }
    return size;
}

void drawViewButton(UiContext& ctx, const ViewOption& option, const char* label, ImVec2 size)
{
    RunSettings& settings  = ctx.settings;
    const bool   active    = settings.view == option.mode;
    const bool   available = RunSettings::isViewAvailable(option.mode);

    bool pressed = false;
    {
        const ui::ScopedColor transparent(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f), !active);
        ImGui::BeginDisabled(!available);
        pressed = ui::iconButton(label, size,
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

[[nodiscard]] float selectorWidth(float segment)
{
    const auto count = static_cast<float>(kViewOptions.size());
    return segment * count + ui::scaled(layout::kViewGap) * (count - 1.0f);
}

struct IdentityRow
{
    bool caption      = true;
    bool shortLabels  = false;
    bool previewLabel = true;
};

[[nodiscard]] const char* previewLabel(bool visible) { return visible ? text::kPreview : ""; }

// Room the preview switch and the fullscreen pill take, up to the right edge.
[[nodiscard]] float actionsWidth(bool labelled)
{
    float width = ui::scaled(layout::kActionMargin) + ui::toggleSwitchSize(previewLabel(labelled)).x;
    if (Platform::canToggleFullscreen())
        width += ui::scaled(layout::kActionGap) + ui::pillButtonWidth(text::kExitFullscreen, ICON_MINIMIZE_2);
    return width;
}

// Drops the caption, the long labels and the switch label, in that order of preference, until the
// centered selector touches nothing.
[[nodiscard]] IdentityRow fitIdentityRow()
{
    const float width  = ImGui::GetWindowWidth();
    const float margin = ui::scaled(layout::kActionMargin);

    constexpr auto kByPreference = std::to_array<IdentityRow>({
        { .caption = true, .shortLabels = false },
        { .caption = false, .shortLabels = false },
        { .caption = true, .shortLabels = true },
        { .caption = false, .shortLabels = true },
        { .caption = false, .shortLabels = true, .previewLabel = false },
    });

    for (const IdentityRow& row : kByPreference)
    {
        const float total = selectorWidth(segmentSize(row.shortLabels ? &ViewOption::shortLabel : &ViewOption::label).x);
        const float x     = (width - total) * 0.5f;
        if (x >= brandEnd(row.caption) + margin && x + total + margin <= width - actionsWidth(row.previewLabel))
            return row;
    }
    return kByPreference.back();
}

// Centered on @p center, moved left if it would pass @p limit, in a row @p rowHeight tall.
void drawViewSelector(UiContext& ctx, const char* ViewOption::*label, float center, float limit, float rowHeight)
{
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ui::scaled(ctx.compact ? layout::kCompactViewPaddingX : layout::kViewPaddingX,
                                   layout::kViewPaddingY));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, ui::scaled(layout::kViewRound));

    const ImVec2 size    = segmentSize(label);
    const float  gap     = ui::scaled(layout::kViewGap);
    const float  padding = ui::scaled(layout::kTrackPadding);
    const float  total   = selectorWidth(size.x);

    ImGui::SetCursorPos(ImVec2(std::min(center - total * 0.5f, limit - total), centeredY(size.y, rowHeight)));

    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImVec2(origin.x - padding, origin.y - padding),
        ImVec2(origin.x + total + padding, origin.y + size.y + padding),
        palette::getColorU32(palette::Color::Track), ui::scaled(layout::kTrackRound));

    for (std::size_t i = 0; i < kViewOptions.size(); ++i)
    {
        if (i > 0)
            ImGui::SameLine(0.0f, gap);
        const ViewOption& option = kViewOptions[i];
        drawViewButton(ctx, option, option.*label, size);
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

    const bool pressed     = ImGui::Button(id, ImVec2(ui::scaled(layout::kWindowButtonWidth), height));
    const bool highlighted = isClose && (ImGui::IsItemHovered() || ImGui::IsItemActive());
    const ImU32 color      = highlighted ? IM_COL32_WHITE : ImGui::GetColorU32(ImGuiCol_Text);

    drawCenteredIcon(icon, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), color, ui::fonts::Body);

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ui::setTooltip("%s", tooltip);

    return pressed && !Platform::isOnResizeEdge(); // A resize from the corner must not close.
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

[[nodiscard]] float frameButtonsWidth()
{
    return Platform::hasNativeFrame() ? 0.0f : ui::scaled(layout::kWindowButtonWidth) * 3.0f;
}

// Minimize, maximize and close, flush with the top right corner.
void drawFrameButtons(UiState& state, float height)
{
    const ImVec2 origin = ImGui::GetWindowPos();
    ImGui::SetCursorScreenPos(ImVec2(origin.x + ImGui::GetWindowWidth() - frameButtonsWidth(), origin.y));

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);

    if (windowButton("##Minimize", "Minimize", ICON_MINUS, height))
        state.post(AppCommand::Minimize);

    ImGui::SameLine(0.0f, 0.0f);
    const bool maximized = Platform::isMaximized();
    if (windowButton("##Maximize", maximized ? "Restore" : "Maximize",
                     maximized ? ICON_RESTORE : ICON_MAXIMIZE, height))
        state.post(AppCommand::ToggleMaximize);

    ImGui::SameLine(0.0f, 0.0f);
    if (windowButton("##Close", "Close", ICON_X, height, true))
        state.post(AppCommand::Exit);

    ImGui::PopStyleVar();
}

void drawActions(UiState& state, bool labelled)
{
    const float height = ui::compactButtonHeight();
    const float x      = ImGui::GetWindowWidth() - actionsWidth(labelled);

    ImGui::SetCursorPos(ImVec2(x, centeredY(ui::toggleSwitchSize(previewLabel(labelled)).y)));
    if (ui::toggleSwitch("##Preview", previewLabel(labelled), state.preview))
        state.post(AppCommand::TogglePreview);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ui::setTooltip("Hide the side panels and show only the charts. (%s)",
                       ui::shortcutLabel(AppCommand::TogglePreview));

    if (!Platform::canToggleFullscreen())
        return;

    // Sized for the longer label, so the pill never shifts when the label changes.
    const ImVec2 size(ui::pillButtonWidth(text::kExitFullscreen, ICON_MINIMIZE_2), height);
    ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - ui::scaled(layout::kActionMargin) - size.x,
                               centeredY(height)));
    drawFullscreenPill(state, size);
}

// =============================================================================
//  Menu bar
// =============================================================================
[[nodiscard]] std::vector<ui::Menu> menusFor(const UiContext& ctx)
{
    return ui::buildMenus({ .fullscreen    = Platform::isFullscreen(),
                            .canFullscreen = Platform::canToggleFullscreen(),
                            .preview       = ctx.state.preview,
                            .compact       = ctx.compact,
                            .smoothMotion  = ctx.settings.smoothMotion,
                            .currentTheme  = ui::ThemeManager::getCurrentThemeName(),
                            .themes        = ui::ThemeManager::getThemeNames(), });
}

void drawMenuBar(UiContext& ctx)
{
    if (!ImGui::BeginMenuBar())
        return;

    ui::drawMenus(menusFor(ctx), ctx.state);

    if (!Platform::hasNativeFrame())
        drawFrameButtons(ctx.state, menuRowHeight());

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

// Closes the bar that either layout opened: it drags the window and ends in a line.
void endBar(UiState& state)
{
    handleWindowDrag(state);

    const ImVec2 min = ImGui::GetWindowPos();
    const float  y   = min.y + ImGui::GetWindowHeight() - 1.0f;
    ImGui::GetWindowDrawList()->AddLine(ImVec2(min.x, y), ImVec2(min.x + ImGui::GetWindowWidth(), y),
                                        palette::getColorU32(palette::Color::Border));

    ImGui::EndChild();
}

// One row: logo, view digits, menu button and window buttons.
void drawCompactBar(UiContext& ctx)
{
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
    ImGui::BeginChild("CompactBar", ImVec2(ctx.width, ctx.height), ImGuiChildFlags_None,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar(2);

    const float margin = ui::scaled(layout::kCompactMargin);
    const float gap    = ui::scaled(layout::kCompactGap);
    const float badge  = ui::scaled(layout::kBadgeSize);
    const ImVec2 menu  = ui::scaled(layout::kCompactMenuWidth, ui::layout::kMenuRowHeight);
    const float menuX  = ctx.width - (Platform::hasNativeFrame() ? margin : frameButtonsWidth()) - menu.x;

    drawThemeBadge(ctx.state, ImVec2(margin, centeredY(badge, compactRowHeight())), badge);
    const float left = margin + badge + gap;
    drawViewSelector(ctx, &ViewOption::digit, (left + menuX - gap) * 0.5f, menuX - gap, compactRowHeight());

    ImGui::SetCursorPos(ImVec2(menuX, centeredY(menu.y, compactRowHeight())));
    ui::drawMenuButton(menusFor(ctx), ctx.state, menu);

    if (!Platform::hasNativeFrame())
        drawFrameButtons(ctx.state, compactRowHeight());

    endBar(ctx.state);
}

// A flat bar in two rows: a shaded menu bar, then the identity row.
void drawWideBar(UiContext& ctx)
{
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
    {
        const ui::ScopedFont font(ui::fonts::Label);
        // The menu bar gets its height from the font and this padding.
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                            ImVec2(ImGui::GetStyle().FramePadding.x,
                                   std::floor((menuRowHeight() - ImGui::GetFontSize()) * 0.5f)));
        // A child with a menu bar gets vertical window padding; the rows below assume none.
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        const ui::ScopedColor shade(ImGuiCol_MenuBarBg,
                                    palette::withAlpha(palette::getColor(palette::Color::Clear),
                                                       layout::kMenuRowShade));

        ImGui::BeginChild("TopBar", ImVec2(ctx.width, ctx.height), ImGuiChildFlags_None,
                          ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar();
        drawMenuBar(ctx);
        ImGui::PopStyleVar();
    }
    ImGui::PopStyleVar(2);

    // The frame padding the selector draws with decides how wide its labels are.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ui::scaled(layout::kViewPaddingX, layout::kViewPaddingY));
    const IdentityRow row = fitIdentityRow();
    ImGui::PopStyleVar();

    drawBrand(ctx.state, row.caption);
    const float width = ImGui::GetWindowWidth();
    drawViewSelector(ctx, row.shortLabels ? &ViewOption::shortLabel : &ViewOption::label, width * 0.5f,
                     width - actionsWidth(row.previewLabel) - ui::scaled(layout::kActionMargin),
                     identityRowHeight());
    drawActions(ctx.state, row.previewLabel);
    endBar(ctx.state);
}

} // namespace

void TopBarPanel::draw(UiContext& ctx)
{
    if (ctx.compact)
        drawCompactBar(ctx);
    else
        drawWideBar(ctx);
}

} // namespace Sortly
