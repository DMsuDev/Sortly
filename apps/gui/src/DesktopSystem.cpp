// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Gui/System.hpp"

#include <foundry/platform/paths.h>
#include <vigil/logging/log_system.h>

#include <cerrno>
#include <cstring>
#include <format>

#if defined(OS_WINDOWS)
    #include <Windows.h>
    extern "C" LONG WINAPI RtlGetVersion(OSVERSIONINFOW* version);
#elif defined(OS_LINUX) || defined(OS_MACOS)
    #include <sys/utsname.h>
#endif

namespace Sortly::System {

    std::string_view getOSName()
    {
        #if defined(OS_WINDOWS)
            return "Windows";
        #elif defined(OS_MACOS)
            return "macOS";
        #elif defined(OS_LINUX)
            return "Linux";
        #else
            return "Unknown";
        #endif
    }

    std::string getOSVersion()
    {
        #if defined(OS_WINDOWS)
            OSVERSIONINFOW info{};
            info.dwOSVersionInfoSize = sizeof(info);
            if (const LONG status = RtlGetVersion(&info); status != 0)
            {
                VIGIL_LOG_WARN("Could not query Windows version (NTSTATUS: {})", status);
                return "Unknown";
            }
            return std::format("{}.{}.{}", info.dwMajorVersion, info.dwMinorVersion, info.dwBuildNumber);

        #elif defined(OS_LINUX) || defined(OS_MACOS)
            struct utsname details{};
            if (uname(&details) != 0)
            {
                VIGIL_LOG_WARN("Could not query OS version: {}", std::strerror(errno));
                return "Unknown";
            }

            return std::format("{} {}", details.release, details.version);
        #else
            return "Unknown";
        #endif
    }

    std::string getArchitecture()
    {
        #if defined(OS_WINDOWS)
            SYSTEM_INFO info{};
            ::GetNativeSystemInfo(&info);

            switch (info.wProcessorArchitecture)
            {
                case PROCESSOR_ARCHITECTURE_AMD64: return "x86_64";
                case PROCESSOR_ARCHITECTURE_ARM:   return "ARM";
                case PROCESSOR_ARCHITECTURE_ARM64: return "ARM64";
                case PROCESSOR_ARCHITECTURE_IA64:  return "IA64";
                case PROCESSOR_ARCHITECTURE_INTEL: return "x86";
                default:                           return "Unknown";
            }
        #elif defined(OS_LINUX) || defined(OS_MACOS)
            struct utsname details{};
            if (uname(&details) != 0)
                return "Unknown";

            return std::string(details.machine);
        #else
            return "Unknown";
        #endif
    }

    std::optional<std::filesystem::path> findAsset(std::string_view relative)
    {
        if (relative.empty())
            return std::nullopt;

        namespace fs = std::filesystem;

        std::error_code ec;
        const fs::path assets = fs::path("assets") / relative;
        const fs::path candidates[] = {
            foundry::platform::executable_directory(ec) / assets,
            assets,
        };

        for (const fs::path& candidate : candidates)
            if (fs::exists(candidate, ec))
                return candidate;

        return std::nullopt;
    }

} // namespace Sortly::System
