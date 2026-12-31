#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

#include "analysis/event_counter.h"

namespace wb {

struct PatternRate {
    std::size_t templateId = 0;
    std::size_t beforeCount = 0;
    std::size_t afterCount = 0;
    double beforeRate = 0.0;  // events per second
    double afterRate = 0.0;
    std::size_t beforePeak = 0;  // busiest interval
    std::size_t afterPeak = 0;
    std::size_t affectedIntervals = 0;
    std::size_t totalIntervals = 0;
    std::int64_t firstSeenAfterMs = 0;  // meaningful only if afterCount > 0
};

// One entry for every template seen in either file.
std::vector<PatternRate> analyzeFrequencies(const EventCounter& before,
                                            const EventCounter& after);

}  // namespace wb
