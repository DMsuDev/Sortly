// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "ThemeFiles.hpp"

#include "Sortly/Theme/ThemeManager.hpp"

#include <vigil/logging/log_system.h>

#if defined(OS_WINDOWS)
    #include <Windows.h>
    #include <commdlg.h>
    #define GLFW_EXPOSE_NATIVE_WIN32
    #include <GLFW/glfw3.h>
    #include <GLFW/glfw3native.h>
#else
    #include <cstdio>
    #include <cstdlib>
    #if defined(OS_LINUX)
        #include <sys/wait.h>
    #endif
#endif

#include <fstream>

namespace Sortly {

std::optional<std::filesystem::path> pickThemePath([[maybe_unused]] GLFWwindow* owner)
{
#if defined(OS_WINDOWS)
    wchar_t path[MAX_PATH] = {};
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner   = glfwGetWin32Window(owner);
    dialog.lpstrFilter = L"Theme (*.json)\0*.json\0All files\0*.*\0";
    dialog.lpstrFile   = path;
    dialog.nMaxFile    = MAX_PATH;
    dialog.lpstrTitle  = L"Import theme";
    dialog.Flags       = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&dialog))
        return std::filesystem::path(path);
    return std::nullopt;
#else
    #if defined(OS_MACOS)
    const char* command = "osascript -e 'POSIX path of (choose file of type {\"json\"} with prompt \"Import theme\")' 2>/dev/null";
    #else
    // Not "zenity || kdialog": that opens a second dialog when the first one is cancelled.
    const char* command = "if command -v zenity >/dev/null 2>&1; then "
                          "zenity --file-selection --title='Import theme' --file-filter='*.json' 2>/dev/null; "
                          "else kdialog --getopenfilename . '*.json' 2>/dev/null; fi";
    #endif
    FILE* pipe = popen(command, "r");
    if (!pipe)
        return std::nullopt;

    std::string line;
    for (int c = fgetc(pipe); c != EOF && c != '\n'; c = fgetc(pipe))
        line.push_back(static_cast<char>(c));
    [[maybe_unused]] const int status = pclose(pipe);
    #if defined(OS_LINUX)
    if (WIFEXITED(status) && WEXITSTATUS(status) == 127)
        VIGIL_LOG_WARN("No file dialog available: install zenity or kdialog");
    #endif

    if (line.empty())
        return std::nullopt;
    return std::filesystem::path(line);
#endif
}

std::string readThemeFile(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    std::string content(ui::ThemeManager::kMaxThemeBytes + 1, '\0');
    in.read(content.data(), static_cast<std::streamsize>(content.size()));
    content.resize(static_cast<std::size_t>(in.gcount()));
    return content;
}

std::optional<std::filesystem::path> userThemesFolder()
{
#if defined(OS_WINDOWS)
    wchar_t appData[MAX_PATH] = {};
    const DWORD length = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        return std::nullopt;
    return std::filesystem::path(appData) / "Sortly" / "themes";
#else
    #if defined(OS_LINUX)
    if (const char* config = std::getenv("XDG_CONFIG_HOME"); config && *config)
        return std::filesystem::path(config) / "sortly" / "themes";
    #endif
    const char* home = std::getenv("HOME");
    if (!home || !*home)
        return std::nullopt;
    #if defined(OS_MACOS)
    return std::filesystem::path(home) / "Library" / "Application Support" / "Sortly" / "themes";
    #else
    return std::filesystem::path(home) / ".config" / "sortly" / "themes";
    #endif
#endif
}

} // namespace Sortly
