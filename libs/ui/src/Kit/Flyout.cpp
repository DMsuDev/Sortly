// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Flyout.hpp"

#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Kit/Scroll.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <cmath>

namespace Sortly::ui {

namespace {

// Seconds. Leaving is quicker than arriving.
constexpr float kSlideIn  = 0.26f;
constexpr float kFadeIn   = 0.16f;
constexpr float kSlideOut = 0.15f;
constexpr float kFadeOut  = 0.13f;
constexpr float kResize   = 0.24f;
constexpr float kPageFade = 0.22f;

// Design pixels.
constexpr float kSlideLeft = 18.0f;
constexpr float kSlideUp   = 14.0f;
constexpr float kPaddingX  = 18.0f;
constexpr float kPaddingY  = 16.0f;
constexpr float kRounding  = 14.0f;
constexpr float kShadowSpread = 40.0f;
constexpr float kShadowOffset = 18.0f;

constexpr float kVeilAlpha = 0.6f;

constexpr ImGuiWindowFlags kFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing;

// The palette colors ignore ImGuiStyleVar_Alpha, so a window fades by what it has drawn.
void fade(ImDrawList& list, float alpha)
{
    if (alpha >= 1.0f)
        return;

    for (ImDrawVert& vertex : list.VtxBuffer)
    {
        const auto old = static_cast<float>((vertex.col & IM_COL32_A_MASK) >> IM_COL32_A_SHIFT);
        vertex.col     = (vertex.col & ~IM_COL32_A_MASK) | (static_cast<ImU32>(old * alpha) << IM_COL32_A_SHIFT);
    }
}

} // namespace

Flyout::Flyout(const char* id) : m_Id(id), m_VeilId(m_Id + "Veil") {}

bool Flyout::draw(int page, const Place& place, bool animate, const std::function<void(int)>& content)
{
    const bool closing = page == 0;
    if (!closing)
    {
        if (m_Page == 0)
        {
            m_Content = 0.0f;
            m_Slide.jump(0.0f);
            m_Alpha.jump(0.0f);
            m_PageAlpha.jump(1.0f);
            m_Height.jump(0.0f);
        }
        else if (page != m_Page)
        {
            m_PageAlpha.jump(0.0f);
        }
        m_Page  = page;
        m_Place = place;
    }
    if (m_Page == 0)
        return false;

    // The first frame only measures the page: it is drawn invisible and nothing moves yet.
    const bool measuring = m_Content <= 0.0f;
    if (!measuring)
    {
        const float delta = ImGui::GetIO().DeltaTime;
        const auto  time  = [animate](float seconds) { return animate ? seconds : 0.0f; };
        m_Slide.start(closing ? 0.0f : 1.0f, time(closing ? kSlideOut : kSlideIn));
        m_Alpha.start(closing ? 0.0f : 1.0f, time(closing ? kFadeOut : kFadeIn));
        m_PageAlpha.start(1.0f, time(kPageFade));
        m_Slide.update(delta);
        m_Alpha.update(delta);
        m_PageAlpha.update(delta);
    }
    if (closing && (measuring || (m_Slide.done() && m_Slide.value() <= 0.0f)))
    {
        m_Page = 0;
        return false;
    }

    const bool pressed = m_Place.veil && drawVeil(closing);
    drawWindow(closing, content);
    if (m_Place.veil)
        ImGui::BringWindowToDisplayBehind(ImGui::FindWindowByName(m_VeilId.c_str()), ImGui::FindWindowByName(m_Id.c_str()));
    return pressed;
}

bool Flyout::drawVeil(bool closing)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowViewport(viewport->ID);
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin(m_VeilId.c_str(), nullptr,
                 kFlags | ImGuiWindowFlags_NoBackground | (closing ? ImGuiWindowFlags_NoInputs : ImGuiWindowFlags_None));
    ImGui::PopStyleVar(3);

    const bool pressed = ImGui::InvisibleButton("##Veil", viewport->Size) && !closing;
    const ImVec4& shade = palette::getColor(palette::Color::Clear);
    ImGui::GetWindowDrawList()->AddRectFilled(
        viewport->Pos, ImVec2(viewport->Pos.x + viewport->Size.x, viewport->Pos.y + viewport->Size.y),
        ImGui::ColorConvertFloat4ToU32(palette::withAlpha(shade, kVeilAlpha * m_Alpha.value())));
    ImGui::End();
    return pressed;
}

void Flyout::drawWindow(bool closing, const std::function<void(int)>& content)
{
    const bool  measuring = m_Content <= 0.0f;
    const auto  side      = m_Place.side;
    const layout::Rect wanted = layout::placeFlyout({ .side    = side,
                                                      .bounds  = m_Place.bounds,
                                                      .anchorY = m_Place.anchorY,
                                                      .width   = m_Place.width,
                                                      .content = measuring ? m_Place.bounds.h : m_Content, });
    layout::Rect rect = wanted;
    if (!measuring)
    {
        if (m_Height.target() <= 0.0f) // Just measured: it starts at its size.
        {
            m_Top.jump(wanted.y);
            m_Height.jump(wanted.h);
        }
        const float seconds = m_Slide.target() > 0.0f && m_Slide.done() ? kResize : 0.0f;
        m_Top.start(wanted.y, seconds);
        m_Height.start(wanted.h, seconds);
        rect.y = m_Top.update(ImGui::GetIO().DeltaTime);
        rect.h = m_Height.update(ImGui::GetIO().DeltaTime);

        const float out = 1.0f - m_Slide.value();
        if (side == layout::FlyoutSide::Left)
            rect.x -= scaled(kSlideLeft) * out;
        else
            rect.y += (side == layout::FlyoutSide::Up ? scaled(kSlideUp) : wanted.h) * out;
    }

    ImGui::SetNextWindowViewport(ImGui::GetMainViewport()->ID);
    ImGui::SetNextWindowPos(ImVec2(std::round(rect.x), std::round(rect.y)));
    ImGui::SetNextWindowSize(ImVec2(std::round(rect.w), std::round(rect.h)));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, scaled(kPaddingX, kPaddingY));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, scaled(kRounding));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, scaled(1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, palette::getColor(palette::Color::Surface));
    ImGui::PushStyleColor(ImGuiCol_Border, palette::getColor(palette::Color::CardBorder));
    const ImGuiWindowFlags input = closing || measuring ? ImGuiWindowFlags_NoInputs : ImGuiWindowFlags_None;
    ImGui::Begin(m_Id.c_str(), nullptr, kFlags | ImGuiWindowFlags_NoScrollWithMouse | input);
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(4);

    ImGuiWindow* window = ImGui::GetCurrentWindow();
    const float padding = window->WindowPadding.y;

    {
        // Under the page; unclipped, as the shadow spills out and the shade reaches the border.
        ImDrawList&  list = *window->DrawList;
        const ImVec2 min  = window->Pos;
        const ImVec2 max(min.x + window->Size.x, min.y + window->Size.y);
        const float  round  = scaled(kRounding);
        const float  border = scaled(1.0f);
        list.PushClipRectFullScreen();
        dropShadow(list, min, max, round, scaled(kShadowSpread), scaled(kShadowOffset));
        gradientRect(list, ImVec2(min.x + border, min.y + border), ImVec2(max.x - border, max.y - border),
                     palette::getColor(palette::Color::Surface), palette::getColor(palette::Color::SurfaceHi),
                     round - border, true);
        list.PopClipRect();
    }

    // One child per page, so each keeps its own scroll.
    ImGui::PushID(m_Page);
    {
        const ScopedColor bare(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f)); // The shade shows through.
        beginScrollArea("##Page", 0.0f, input);
    }
    content(m_Page);
    const float used = ImGui::GetCursorPosY() - ImGui::GetStyle().ItemSpacing.y;
    ImGui::EndChild();
    ImGui::PopID();
    m_Content = padding * 2.0f + std::max(used, 1.0f);

    const float alpha = measuring ? 0.0f : m_Alpha.value();
    fade(*window->DrawList, alpha);
    for (ImGuiWindow* child : ImGui::GetCurrentContext()->Windows)
        if (child != window && child->RootWindow == window && child->Active)
            fade(*child->DrawList, alpha * m_PageAlpha.value());

    ImGui::End();
}

} // namespace Sortly::ui
