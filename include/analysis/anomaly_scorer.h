#pragma once
#include <cstddef>
#include <string_view>
#include <vector>

#include "analysis/change_detector.h"

namespace wb {

struct ScoreWeights {
    double magnitude = 0.5;
    double persistence = 0.3;
    double novelty = 0.2;
    double missingMinSeverity = 0.8;
};

struct Anomaly {
    Change change;
    double score;  // 0 to 100: what to check first, not a proven root cause
};

double severityWeight(std::string_view level);

Anomaly scoreChange(const Change& change, std::string_view level,
                    const ScoreWeights& weights = {});

// The k highest scores, best first, selected with MaxHeap.
std::vector<Anomaly> topAnomalies(const std::vector<Anomaly>& anomalies, std::size_t k);

}  // namespace wb
