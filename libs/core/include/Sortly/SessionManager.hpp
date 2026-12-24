// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/SortTypes.hpp"

#include <cstdint>
#include <memory>
#include <random>

namespace Sortly {

/// @brief Why a session could not be created.
enum class SessionError
{
    None,
    NoAlgorithm, // sortrace has no algorithm for the requested type.
    NoData,       // The dataset came out empty.
};

struct SessionResult
{
    std::unique_ptr<SortSession> session;
    SessionError error = SessionError::None;
};

/// @brief The dataset of @p elementCount elements: values from 1 to 500, or to the element count
/// when 500 would make them repeat.
[[nodiscard]] DataSetConfig datasetConfig(int elementCount);

/// @brief Builds sessions and seeds their datasets.
/// Ownership of each session goes to the caller, so nothing here can leave a
/// frontend holding a dangling pointer.
class SessionManager
{
public:
    /// @brief Sessions created with the same seed and config start from identical data.
    void setSeed(std::uint32_t seed) { m_Seed = seed; }

    /// @brief Creates a session with a freshly built, shuffled dataset.
    [[nodiscard]] SessionResult createSession(SortAlgorithmType type, const DataSetConfig& config);

private:
    std::uint32_t m_Seed = std::random_device{}();
};

} // namespace Sortly
