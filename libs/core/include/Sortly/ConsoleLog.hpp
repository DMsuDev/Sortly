// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <vigil/logging/log_level.h>

#include <cstddef>
#include <deque>
#include <mutex>
#include <string>
#include <string_view>

namespace Sortly {

struct ConsoleLine
{
    vigil::LogLevel level = vigil::LogLevel::Info;
    std::string     text; ///< "HH:MM:SS  Level  message"
};

/// @brief The last lines of the application log, kept in memory for the integrated console.
class ConsoleLog
{
public:
    static constexpr std::size_t kCapacity = 1000;

    [[nodiscard]] static ConsoleLog& instance();

    /// @brief Starts receiving Vigil messages. Call after LogSystem::Init().
    void attach();

    void clear();
    void push(vigil::LogLevel level, std::string_view message);

    /// @brief Calls @p fn(const std::deque<ConsoleLine>&) with the lines locked.
    template <typename Fn>
    void visit(Fn&& fn)
    {
        const std::scoped_lock lock(m_Mutex);
        fn(m_Lines);
    }

private:
    ConsoleLog() = default;

    // Recursive: something logged while the lines are being drawn must not deadlock.
    std::recursive_mutex    m_Mutex;
    std::deque<ConsoleLine> m_Lines;
};

} // namespace Sortly
