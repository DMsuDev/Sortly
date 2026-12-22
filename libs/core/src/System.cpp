// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/System.hpp"

#include <algorithm>
#include <utility>

using foundry::types::SemanticVersion;

namespace Sortly::System {

    namespace impl {
        namespace {
            float           s_globalScale     = 1.0f;
            float           s_scaleMultiplier = 1.0f;
            std::string     s_gpuVendor;
            std::string     s_glRenderer;
            SemanticVersion s_glVersion{ 0, 0, 0 };
        }

        void setGlobalScale(float scale) noexcept           { s_globalScale     = std::max(0.1f, scale); }
        void setScaleMultiplier(float scale) noexcept       { s_scaleMultiplier = std::max(0.1f, scale); }
        void setGPUVendor(std::string_view vendor)          { s_gpuVendor       = vendor; }
        void setGLRenderer(std::string_view renderer)       { s_glRenderer      = renderer; }
        void setGLVersion(SemanticVersion version) noexcept { s_glVersion       = std::move(version); }
    }

    float getGlobalScale() noexcept { return impl::s_globalScale * impl::s_scaleMultiplier; }

    const SemanticVersion& getSortlyVersion()
    {
        static const SemanticVersion version{
            SORTLY_VERSION_MAJOR,
            SORTLY_VERSION_MINOR,
            SORTLY_VERSION_PATCH,
            SORTLY_VERSION_PRERELEASE
        };
        return version;
    }

    const std::string& getGPUVendor() noexcept      { return impl::s_gpuVendor; }
    const std::string& getGLRenderer() noexcept     { return impl::s_glRenderer; }
    const SemanticVersion& getGLVersion() noexcept  { return impl::s_glVersion; }

    std::string toUtf8(const std::filesystem::path& path)
    {
        const auto u8 = path.u8string();
        return { reinterpret_cast<const char*>(u8.data()), u8.size() };
    }

    bool isDebugBuild() noexcept
    {
        #if defined(SORTLY_DEBUG)
            return true;
        #else
            return false;
        #endif
    }

} // namespace Sortly::System
