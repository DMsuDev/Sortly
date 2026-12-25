// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Theme/ThemeManager.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/System.hpp"
#include "Sortly/Theme/ThemeSnapshot.hpp"

#include <vigil/logging/log_system.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include <system_error>

namespace Sortly::ui {

namespace {

using Json = nlohmann::json;
using StyleValue = ThemeSnapshot::StyleValue;

std::map<std::string, Json> s_themes;
std::set<std::string> s_builtIns;
std::map<std::string, ThemeManager::ThemeHandler> s_themeHandlers;
std::map<std::string, ThemeManager::StyleHandler> s_styleHandlers;

// What every handler held when it was registered: the library's own defaults, with sizes in
// design pixels. Each theme change starts from them, so a theme never inherits the previous one.
ThemeSnapshot s_native;

std::string s_current;
std::optional<std::string> s_pending;
std::optional<ThemeTransition> s_fade;

constexpr float kFadeSeconds = 0.18f;

float scaleOf(const ThemeManager::Style& style)
{
    return style.needsScaling ? scaled(1.0f) : 1.0f;
}

// Design pixels -> clamped to the style's range -> scaled to the display.
void writeFloat(const ThemeManager::Style& style, float* target, float design)
{
    *target = std::clamp(design, style.min, style.max) * scaleOf(style);
}

void writeVector(const ThemeManager::Style& style, ImVec2* target, const ImVec2& design)
{
    const float scale = scaleOf(style);
    *target = ImVec2(std::clamp(design.x, style.min, style.max) * scale,
                     std::clamp(design.y, style.min, style.max) * scale);
}

std::map<std::string, ImVec4> colorsOf(const ThemeManager::ThemeHandler& handler)
{
    std::map<std::string, ImVec4> values;
    for (const auto& [key, id] : handler.colorMap)
        values[key] = handler.getFunction(id);
    return values;
}

std::map<std::string, StyleValue> stylesOf(const ThemeManager::StyleHandler& handler)
{
    std::map<std::string, StyleValue> values;
    for (const auto& [key, style] : handler.styleMap)
    {
        if (const auto* scalar = std::get_if<float*>(&style.value))
            values[key] = **scalar;
        else if (const auto* vector = std::get_if<ImVec2*>(&style.value))
            values[key] = **vector;
    }
    return values;
}

// Everything the handlers hold now, sizes in display pixels.
ThemeSnapshot capture()
{
    ThemeSnapshot snapshot;
    for (const auto& [section, handler] : s_themeHandlers)
        snapshot.colors[section] = colorsOf(handler);
    for (const auto& [section, handler] : s_styleHandlers)
        snapshot.styles[section] = stylesOf(handler);
    return snapshot;
}

// Writes the values as they are. Sections and keys nobody registered are ignored.
void apply(const ThemeSnapshot& snapshot)
{
    for (const auto& [section, values] : snapshot.colors)
    {
        const auto handler = s_themeHandlers.find(section);
        if (handler == s_themeHandlers.end())
            continue;

        for (const auto& [key, color] : values)
            if (const auto id = handler->second.colorMap.find(key); id != handler->second.colorMap.end())
                handler->second.setFunction(id->second, color);
    }

    for (const auto& [section, values] : snapshot.styles)
    {
        const auto handler = s_styleHandlers.find(section);
        if (handler == s_styleHandlers.end())
            continue;

        for (const auto& [key, value] : values)
        {
            const auto style = handler->second.styleMap.find(key);
            if (style == handler->second.styleMap.end())
                continue;

            if (const auto* scalar = std::get_if<float*>(&style->second.value))
                **scalar = std::get<float>(value);
            else if (const auto* vector = std::get_if<ImVec2*>(&style->second.value))
                **vector = std::get<ImVec2>(value);
        }
    }
}

void restoreNative()
{
    ThemeSnapshot native = s_native;
    for (auto& [section, values] : native.styles)
    {
        for (auto& [key, value] : values)
        {
            const float scale = scaleOf(s_styleHandlers.at(section).styleMap.at(key));
            if (auto* scalar = std::get_if<float>(&value))
                *scalar *= scale;
            else if (auto* vector = std::get_if<ImVec2>(&value))
                *vector = ImVec2(vector->x * scale, vector->y * scale);
        }
    }
    apply(native);
}

void applyColors(const std::string& theme, const Json& colorsJson)
{
    for (const auto& [section, content] : colorsJson.items())
    {
        const auto handler = s_themeHandlers.find(section);
        if (handler == s_themeHandlers.end())
        {
            VIGIL_LOG_WARN("Theme '{}': no color handler for '{}'", theme, section);
            continue;
        }
        if (!content.is_object())
            continue;

        for (const auto& [key, value] : content.items())
        {
            const auto id = handler->second.colorMap.find(key);
            if (id == handler->second.colorMap.end())
            {
                VIGIL_LOG_WARN("Theme '{}': unknown color '{}.{}'", theme, section, key);
                continue;
            }

            std::optional<ImVec4> color;
            if (value.is_string())
                color = ThemeManager::parseColorString(value.get<std::string>());

            if (!color)
            {
                VIGIL_LOG_WARN("Theme '{}': invalid color for '{}.{}'", theme, section, key);
                continue;
            }
            handler->second.setFunction(id->second, *color);
        }

        // A theme that picks its own accent must not keep the end of another one's gradient.
        if (content.contains("accent") && !content.contains("accent-end"))
        {
            const auto& colors = handler->second.colorMap;
            const auto  accent = colors.find("accent");
            const auto  end    = colors.find("accent-end");
            if (accent != colors.end() && end != colors.end())
                handler->second.setFunction(end->second, handler->second.getFunction(accent->second));
        }
    }
}

void applyStyles(const std::string& theme, const Json& stylesJson)
{
    for (const auto& [section, content] : stylesJson.items())
    {
        const auto handler = s_styleHandlers.find(section);
        if (handler == s_styleHandlers.end())
        {
            VIGIL_LOG_WARN("Theme '{}': no style handler for '{}'", theme, section);
            continue;
        }
        if (!content.is_object())
            continue;

        for (const auto& [key, value] : content.items())
        {
            const auto found = handler->second.styleMap.find(key);
            if (found == handler->second.styleMap.end())
            {
                VIGIL_LOG_WARN("Theme '{}': unknown style '{}.{}'", theme, section, key);
                continue;
            }
            const ThemeManager::Style& style = found->second;

            if (value.is_number())
            {
                if (const auto* scalar = std::get_if<float*>(&style.value))
                    writeFloat(style, *scalar, value.get<float>());
                else
                    VIGIL_LOG_WARN("Theme '{}': '{}.{}' expects two numbers", theme, section, key);
            }
            else if (value.is_array() && value.size() == 2 && value[0].is_number() && value[1].is_number())
            {
                if (const auto* vector = std::get_if<ImVec2*>(&style.value))
                    writeVector(style, *vector, ImVec2(value[0].get<float>(), value[1].get<float>()));
                else
                    VIGIL_LOG_WARN("Theme '{}': '{}.{}' expects one number", theme, section, key);
            }
            else
            {
                VIGIL_LOG_WARN("Theme '{}': invalid value for '{}.{}'", theme, section, key);
            }
        }
    }
}

// The base goes first, so the theme only has to state what differs from it.
void applyWithBase(const std::string& name, std::vector<std::string>& chain)
{
    if (std::ranges::find(chain, name) != chain.end())
    {
        VIGIL_LOG_ERROR("Theme '{}' is part of a base cycle", name);
        return;
    }

    const auto found = s_themes.find(name);
    if (found == s_themes.end())
    {
        VIGIL_LOG_ERROR("Base theme '{}' does not exist", name);
        return;
    }
    chain.push_back(name);

    const Json& theme = found->second;

    if (const auto base = theme.find("base"); base != theme.end())
    {
        if (base->is_string())
            applyWithBase(base->get<std::string>(), chain);
        else
            VIGIL_LOG_ERROR("Theme '{}' has an invalid base", name);
    }

    if (const auto colorsJson = theme.find("colors"); colorsJson != theme.end() && colorsJson->is_object())
        applyColors(name, *colorsJson);

    if (const auto stylesJson = theme.find("styles"); stylesJson != theme.end() && stylesJson->is_object())
        applyStyles(name, *stylesJson);
}

// Names become file names: no path or shell characters, and short enough for a menu.
bool isFileName(std::string_view name)
{
    constexpr std::size_t kMaxCharacters = 40;

    std::size_t characters = 0;
    for (const char c : name)
    {
        const auto byte = static_cast<unsigned char>(c);
        if (byte < 0x20 || std::string_view(R"(\/:*?"<>|)").contains(c))
            return false;
        if ((byte & 0xC0u) != 0x80u) // UTF-8 continuation bytes belong to the character before.
            ++characters;
    }
    return characters > 0 && characters <= kMaxCharacters;
}

// False when following "base" from @p theme reaches a missing theme or @p name again.
bool hasUsableBase(const Json& theme, const std::string& name)
{
    const Json* current = &theme;
    for (std::size_t steps = 0; steps <= s_themes.size(); ++steps)
    {
        const auto base = current->find("base");
        if (base == current->end())
            return true;
        if (!base->is_string() || base->get<std::string>() == name)
            return false;

        const auto next = s_themes.find(base->get<std::string>());
        if (next == s_themes.end())
            return false;
        current = &next->second;
    }
    return false;
}

bool writeFile(const std::filesystem::path& folder, const std::string& name, std::string_view content)
{
    std::error_code ec;
    std::filesystem::create_directories(folder, ec);

    const std::u8string file = std::u8string(name.begin(), name.end()) + u8".json";
    std::ofstream out(folder / std::filesystem::path(file), std::ios::binary);
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    out.close();
    return !out.fail();
}

} // namespace

// ================================================
// REGISTRATION
// ================================================

void ThemeManager::addThemeHandler(const std::string& name, const ColorMap& colors,
                                   const std::function<ImVec4(std::uint32_t)>& getter,
                                   const std::function<void(std::uint32_t, ImVec4)>& setter)
{
    s_themeHandlers[name] = { .colorMap = colors, .getFunction = getter, .setFunction = setter };
    s_native.colors[name] = colorsOf(s_themeHandlers[name]);
}

void ThemeManager::addStyleHandler(const std::string& name, const StyleMap& styleMap)
{
    s_styleHandlers[name] = { styleMap };
    s_native.styles[name] = stylesOf(s_styleHandlers[name]);
}

void ThemeManager::clearHandlers()
{
    s_themeHandlers.clear();
    s_styleHandlers.clear();
    s_native = {};
    s_fade.reset();
}

// ================================================
// THEMES
// ================================================

bool ThemeManager::addTheme(const std::string& content)
{
    Json theme = Json::parse(content, nullptr, false);
    if (!theme.is_object() || !theme.contains("name") || !theme["name"].is_string())
    {
        VIGIL_LOG_ERROR("Invalid theme: it must be a JSON object with a \"name\"");
        return false;
    }

    const std::string name = theme["name"].get<std::string>();
    s_themes[name] = std::move(theme);
    return true;
}

void ThemeManager::addBuiltInTheme(const std::string& content)
{
    const Json theme = Json::parse(content, nullptr, false);
    if (addTheme(content))
        s_builtIns.insert(theme["name"].get<std::string>());
}

std::expected<ImportedTheme, ThemeError>
ThemeManager::importTheme(std::string_view content, const std::optional<std::filesystem::path>& folder)
{
    if (content.empty() || content.size() > kMaxThemeBytes)
        return std::unexpected(ThemeError::Unreadable);

    Json theme = Json::parse(content, nullptr, false);
    if (!theme.is_object() || !theme.contains("name") || !theme["name"].is_string())
        return std::unexpected(ThemeError::NotATheme);

    const std::string name = theme["name"].get<std::string>();
    if (!isFileName(name))
        return std::unexpected(ThemeError::BadName);
    if (s_builtIns.contains(name))
        return std::unexpected(ThemeError::BuiltIn);
    if (!hasUsableBase(theme, name))
        return std::unexpected(ThemeError::MissingBase);

    s_themes[name] = std::move(theme);
    return ImportedTheme{ .name = name, .saved = folder && writeFile(*folder, name, content) };
}

std::size_t ThemeManager::loadDirectory(const std::filesystem::path& dir)
{
    namespace fs = std::filesystem;

    std::error_code ec;
    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(dir, ec))
        if (entry.is_regular_file(ec) && entry.path().extension() == ".json")
            files.push_back(entry.path());
    std::ranges::sort(files);

    std::size_t loaded = 0;
    for (const fs::path& file : files)
    {
        std::ifstream in(file);
        std::ostringstream content;
        content << in.rdbuf();

        if (addTheme(content.str()))
            ++loaded;
        else
            VIGIL_LOG_WARN("Theme file '{}' skipped", System::toUtf8(file.filename()));
    }

    if (loaded > 0)
        VIGIL_LOG_INFO("Loaded {} custom theme(s) from '{}'", loaded, System::toUtf8(dir));

    return loaded;
}

bool ThemeManager::changeTheme(const std::string& name)
{
    if (!s_themes.contains(name))
    {
        VIGIL_LOG_ERROR("Theme '{}' does not exist", name);
        return false;
    }

    // A running fade would overwrite what is applied here on its next step.
    s_fade.reset();
    restoreNative();

    std::vector<std::string> chain;
    applyWithBase(name, chain);

    s_current = name;
    VIGIL_LOG_DEBUG("Theme applied: {}", name);
    return true;
}

void ThemeManager::reapplyCurrentTheme()
{
    if (!s_current.empty())
        changeTheme(s_current);
}

void ThemeManager::requestChange(const std::string& name)
{
    s_pending = name;
}

void ThemeManager::update(float deltaTime)
{
    if (s_pending)
    {
        const std::string name = std::move(*s_pending);
        s_pending.reset();

        const bool    hadTheme = !s_current.empty();
        ThemeSnapshot from     = capture();
        if (changeTheme(name) && hadTheme)
        {
            // changeTheme() applied the new theme: keep it as the target and go back.
            ThemeSnapshot to = capture();
            apply(from);
            s_fade.emplace(std::move(from), std::move(to), kFadeSeconds);
        }
        return;
    }

    if (!s_fade)
        return;

    apply(s_fade->advance(deltaTime));
    if (s_fade->done())
        s_fade.reset();
}

// ================================================
// QUERIES / EXPORT
// ================================================

std::vector<std::string> ThemeManager::getThemeNames()
{
    std::vector<std::string> names;
    names.reserve(s_themes.size());
    for (const auto& [name, theme] : s_themes)
        names.push_back(name);
    return names;
}

std::size_t ThemeManager::getThemeCount()
{
    return s_themes.size();
}

const std::string& ThemeManager::getCurrentThemeName()
{
    return s_current;
}

Json ThemeManager::exportCurrentTheme(const std::string& name)
{
    Json theme = Json::object();
    theme["name"] = name;
    theme["colors"] = Json::object();
    theme["styles"] = Json::object();

    const ThemeSnapshot current = capture();
    for (const auto& [section, values] : current.colors)
        for (const auto& [key, color] : values)
            theme["colors"][section][key] = colorToString(color);

    const float scale = scaled(1.0f);
    for (const auto& [section, values] : current.styles)
    {
        for (const auto& [key, value] : values)
        {
            const float divisor = s_styleHandlers.at(section).styleMap.at(key).needsScaling ? scale : 1.0f;

            if (const auto* scalar = std::get_if<float>(&value))
                theme["styles"][section][key] = *scalar / divisor;
            else if (const auto* vector = std::get_if<ImVec2>(&value))
                theme["styles"][section][key] = { vector->x / divisor, vector->y / divisor };
        }
    }

    return theme;
}

std::optional<ImVec4> ThemeManager::parseColorString(const std::string& text)
{
    if (text == "auto")
        return ImVec4(0.0f, 0.0f, 0.0f, -1.0f);

    if ((text.size() != 7 && text.size() != 9) || text.front() != '#')
        return std::nullopt;

    std::uint32_t rgba = 0;
    const char* const first = text.data() + 1;
    const char* const last = text.data() + text.size();
    const auto [end, error] = std::from_chars(first, last, rgba, 16);
    if (error != std::errc{} || end != last)
        return std::nullopt;

    if (text.size() == 7)
        rgba = (rgba << 8) | 0xFFu;

    const auto channel = [rgba](unsigned shift) { return static_cast<float>((rgba >> shift) & 0xFFu) / 255.0f; };
    return ImVec4(channel(24), channel(16), channel(8), channel(0));
}

std::string ThemeManager::colorToString(const ImVec4& color)
{
    if (color.w < 0.0f)
        return "auto";

    const auto byte = [](float value) { return static_cast<unsigned>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f)); };

    char buffer[10];
    std::snprintf(buffer, sizeof(buffer), "#%02X%02X%02X%02X", byte(color.x), byte(color.y), byte(color.z), byte(color.w));
    return buffer;
}

const std::map<std::string, ThemeManager::ThemeHandler>& ThemeManager::getThemeHandlers()
{
    return s_themeHandlers;
}

const std::map<std::string, ThemeManager::StyleHandler>& ThemeManager::getStyleHandlers()
{
    return s_styleHandlers;
}

} // namespace Sortly::ui
