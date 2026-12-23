// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/ConsoleLog.hpp"

#include <vigil/logging/log_system.h>

#include <ctime>
#include <format>

namespace Sortly {

namespace {

// Vigil hands over the bare message: the console adds the local time itself.
std::tm localTime()
{
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(OS_WINDOWS)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    return local;
}

} // namespace

ConsoleLog& ConsoleLog::instance()
{
    static ConsoleLog s_log;
    return s_log;
}

void ConsoleLog::attach()
{
    vigil::LogSystem::SetOnMessage([](const vigil::LogMessageEvent& event) {
        instance().push(event.Level, event.Message);
    });
}

void ConsoleLog::clear()
{
    const std::scoped_lock lock(m_Mutex);
    m_Lines.clear();
}

void ConsoleLog::push(vigil::LogLevel level, std::string_view message)
{
    const std::tm local = localTime();
    std::string text = std::format("{:02}:{:02}:{:02}  {}  {}",
                                   local.tm_hour, local.tm_min, local.tm_sec, vigil::ToString(level), message);

    const std::scoped_lock lock(m_Mutex);
    m_Lines.push_back({ .level = level, .text = std::move(text) });
    while (m_Lines.size() > kCapacity)
        m_Lines.pop_front();
}

} // namespace Sortly
