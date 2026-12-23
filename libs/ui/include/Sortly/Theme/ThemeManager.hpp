// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>
#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace Sortly::ui {

/// @brief Why a theme file cannot be imported.
enum class ThemeError : std::uint8_t
{
    Unreadable,  ///< Empty, or larger than ThemeManager::kMaxThemeBytes.
    NotATheme,   ///< Not a JSON object with a text "name".
    BadName,     ///< The name cannot be used as a file name.
    BuiltIn,     ///< A built-in theme has that name.
    MissingBase, ///< Its "base" does not exist, or leads back to itself.
};

struct ImportedTheme
{
    std::string name;
    bool        saved = false; ///< Written to the folder, so it is there on the next start.
};

/// @brief Loads, applies and exports themes.
class ThemeManager
{
public:
    using ColorMap = std::map<std::string, std::uint32_t>;

    struct Style
    {
        std::variant<ImVec2*, float*> value;
        float min{0.0f};
        float max{1.0f};
        bool needsScaling{false};
    };
    using StyleMap = std::map<std::string, Style>;

    struct ThemeHandler
    {
        ColorMap colorMap;
        std::function<ImVec4(std::uint32_t)> getFunction;
        std::function<void(std::uint32_t, ImVec4)> setFunction;
    };

    struct StyleHandler
    {
        StyleMap styleMap;
    };

    // --- Registration ---------------------------------------------------------

    /// @brief Registers the colors of a library. Its current values become its "native" ones.
    static void addThemeHandler(const std::string& name, const ColorMap& colors,
                                const std::function<ImVec4(std::uint32_t)>& getter,
                                const std::function<void(std::uint32_t, ImVec4)>& setter);

    /// @brief Registers the styles of a library. Its current values become its "native" ones.
    static void addStyleHandler(const std::string& name, const StyleMap& styleMap);

    /// @brief Forgets every handler (their pointers die with the library contexts).
    static void clearHandlers();

    // --- Themes ---------------------------------------------------------------

    /// @brief Adds a theme from JSON text. Replaces one with the same name.
    /// @return False if the JSON is not an object with a "name".
    static bool addTheme(const std::string& content);

    /// @brief Like addTheme(), for a theme that imported files cannot replace.
    static void addBuiltInTheme(const std::string& content);

    static constexpr std::size_t kMaxThemeBytes = std::size_t{ 1024 } * 1024;

    /// @brief Adds a theme the user brought in, after checking it can be used.
    /// @param folder Where to keep a copy, named after the theme; none keeps it for this run only.
    [[nodiscard]] static std::expected<ImportedTheme, ThemeError>
    importTheme(std::string_view content, const std::optional<std::filesystem::path>& folder);

    /// @brief Adds every *.json of @p dir. Returns how many were added.
    static std::size_t loadDirectory(const std::filesystem::path& dir);

    /// @brief Applies a theme right now. Only call it outside a frame.
    /// @return False (nothing changes) if no theme has that name.
    static bool changeTheme(const std::string& name);

    /// @brief Applies the current theme again (e.g. after the display scale changed).
    static void reapplyCurrentTheme();

    /// @brief Asks for a theme; the next update() applies it.
    static void requestChange(const std::string& name);
    static void requestNext();

    /// @brief Starts a fade to a requested theme and advances it. Call once per frame, before
    /// beginFrame(). changeTheme() and reapplyCurrentTheme() cancel a running fade.
    static void update(float deltaTime);

    // --- Queries / export -----------------------------------------------------

    [[nodiscard]] static std::vector<std::string> getThemeNames();
    [[nodiscard]] static std::size_t getThemeCount();
    [[nodiscard]] static const std::string& getCurrentThemeName();

    /// @brief Current colors and styles as theme JSON (sizes are stored unscaled).
    [[nodiscard]] static nlohmann::json exportCurrentTheme(const std::string& name);

    /// @brief "#RRGGBB", "#RRGGBBAA" or "auto" (ImPlot's automatic color).
    [[nodiscard]] static std::optional<ImVec4> parseColorString(const std::string& text);
    [[nodiscard]] static std::string colorToString(const ImVec4& color);

    [[nodiscard]] static const std::map<std::string, ThemeHandler>& getThemeHandlers();
    [[nodiscard]] static const std::map<std::string, StyleHandler>& getStyleHandlers();

private:
    ThemeManager() = default;
};

/// @brief Registers the ImGui, ImPlot and Sortly handlers with the ThemeManager.
void registerThemeHandlers();

} // namespace Sortly::ui
