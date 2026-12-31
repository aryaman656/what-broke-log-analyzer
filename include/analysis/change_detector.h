#pragma once
#include <cstddef>
#include <vector>

#include "analysis/frequency_analyzer.h"
#include "parser/drain_parser.h"

namespace wb {

enum class ChangeType { New, Spiked, Missing };

struct DetectorConfig {
    std::size_t newMinCount = 3;
    std::size_t newMinSevereCount = 1;  // for ERROR and FATAL
    double spikeRatio = 3.0;
    std::size_t spikeMinCount = 20;
    double missingMinExpected = 10.0;
    double missingMaxFraction = 0.1;
    double epsilon = 1e-6;
};

struct Change {
    ChangeType type;
    PatternRate rate;
    double ratio;  // (afterRate + epsilon) / (beforeRate + epsilon)
};

std::vector<Change> detectChanges(const std::vector<PatternRate>& rates,
                                  const std::vector<LogTemplate>& templates,
                                  const DetectorConfig& config = {});

}  // namespace wb
