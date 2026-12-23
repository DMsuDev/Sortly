// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <foundry/types/semantic_version.h>

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace Sortly::System {

    namespace impl {
        void setGlobalScale(float scale) noexcept;
        void setScaleMultiplier(float scale) noexcept;

        void setGPUVendor(std::string_view vendor);
        void setGLRenderer(std::string_view renderer);
        void setGLVersion(foundry::types::SemanticVersion version) noexcept;
    }

    /// @brief Current global display scale (1.0 = 96 dpi). UI thread only.
    [[nodiscard]] float getGlobalScale() noexcept;

    /// @brief Sortly semantic version, including any prerelease suffix.
    [[nodiscard]] const foundry::types::SemanticVersion& getSortlyVersion();

    [[nodiscard]] std::string_view getOSName();

    /// @brief OS version string (kernel release/version on Linux and macOS), or "Unknown".
    [[nodiscard]] std::string getOSVersion();

    [[nodiscard]] std::string_view getArchitecture();

    [[nodiscard]] const std::string& getGPUVendor() noexcept;
    [[nodiscard]] const std::string& getGLRenderer() noexcept;
    [[nodiscard]] const foundry::types::SemanticVersion& getGLVersion() noexcept;

    [[nodiscard]] bool isDebugBuild() noexcept;

    /// @brief UTF-8 text of @p path. path::string() throws on Windows for characters outside the
    /// ANSI code page, and ImGui and the logger expect UTF-8.
    [[nodiscard]] std::string toUtf8(const std::filesystem::path& path);

    /// @brief Resolves assets/<relative> next to the executable, falling back to the working directory.
    [[nodiscard]] std::optional<std::filesystem::path> findAsset(std::string_view relative);

} // namespace Sortly::System
