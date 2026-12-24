// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/SessionManager.hpp"

#include <sortrace/algorithms/factory.hpp>

#include <vigil/logging/log_system.h>

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>

namespace Sortly {

sortrace::LogSink vigilLogSink()
{
    return [](sortrace::LogLevel level, std::string_view message) {
        const std::string text(message);
        switch (level)
        {
            case sortrace::LogLevel::Trace: VIGIL_LOG_TRACE("{}", text); break;
            case sortrace::LogLevel::Debug: VIGIL_LOG_DEBUG("{}", text); break;
            case sortrace::LogLevel::Info:  VIGIL_LOG_INFO ("{}", text); break;
            case sortrace::LogLevel::Warn:  VIGIL_LOG_WARN ("{}", text); break;
            case sortrace::LogLevel::Error: VIGIL_LOG_ERROR("{}", text); break;
        }
    };
}

DataSetConfig datasetConfig(int elementCount)
{
    // The range is pinned to the requested count so the builder never clamps it.
    return { .count    = elementCount,
             .minCount = 1,
             .maxCount = elementCount,
             .maxValue = std::max(DataSetConfig{}.maxValue, elementCount), };
}

SessionResult SessionManager::createSession(SortAlgorithmType type, const DataSetConfig& config)
{
    auto algorithm = sortrace::make<SortValue>(type);
    if (!algorithm)
        return { .session = nullptr, .error = SessionError::NoAlgorithm };

    std::mt19937 rng{ m_Seed };
    auto data = sortrace::DataSetBuilder::buildShuffled<SortValue>(config, rng);
    if (data.empty())
        return { .session = nullptr, .error = SessionError::NoData };

    auto session = std::make_unique<SortSession>();
    session->setLogSink(vigilLogSink());
    session->setAlgorithm(std::move(algorithm));
    session->setData(std::move(data));

    return { .session = std::move(session), .error = SessionError::None };
}

} // namespace Sortly
