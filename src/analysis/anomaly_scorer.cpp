#include "analysis/anomaly_scorer.h"

#include <algorithm>
#include <cmath>

#include "structures/max_heap.h"

namespace wb {

double severityWeight(std::string_view level) {
    if (level == "FATAL") return 1.0;
    if (level == "ERROR") return 0.85;
    if (level == "WARN") return 0.6;
    if (level == "INFO") return 0.4;
    return 0.2;
}

Anomaly scoreChange(const Change& change, std::string_view level, const ScoreWeights& w) {
    const PatternRate& r = change.rate;
    double severity = severityWeight(level);
    double magnitude = 0.0;
    double persistence = r.totalIntervals == 0
        ? 0.0
        : static_cast<double>(r.affectedIntervals) / static_cast<double>(r.totalIntervals);

    if (change.type == ChangeType::New) {
        magnitude = std::log10(1.0 + static_cast<double>(r.afterCount)) / 3.0;
    } else if (change.type == ChangeType::Spiked) {
        const double peakRatio = static_cast<double>(r.afterPeak) /
                                 static_cast<double>(std::max<std::size_t>(r.beforePeak, 1));
        magnitude = std::log2(std::max({change.ratio, peakRatio, 1.0})) / 5.0;
    } else {
        magnitude = 1.0 - r.afterRate / r.beforeRate;
        persistence = 1.0 - persistence;
        severity = std::max(severity, w.missingMinSeverity);
    }

    const double novelty = change.type == ChangeType::New ? 1.0 : 0.0;
    const double score = 100.0 * severity *
        (w.magnitude * std::clamp(magnitude, 0.0, 1.0) +
         w.persistence * std::clamp(persistence, 0.0, 1.0) + w.novelty * novelty);
    return {change, score};
}

std::vector<Anomaly> topAnomalies(const std::vector<Anomaly>& anomalies, std::size_t k) {
    std::vector<HeapItem> items;
    items.reserve(anomalies.size());
    for (std::size_t i = 0; i < anomalies.size(); ++i)
        items.push_back({anomalies[i].score, i});

    MaxHeap heap(std::move(items));
    std::vector<Anomaly> result;
    while (!heap.empty() && result.size() < k) result.push_back(anomalies[heap.pop().index]);
    return result;
}

}  // namespace wb
