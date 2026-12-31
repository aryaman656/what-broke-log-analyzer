#include "analysis/change_detector.h"

#include <algorithm>

namespace wb {

std::vector<Change> detectChanges(const std::vector<PatternRate>& rates,
                                  const std::vector<LogTemplate>& templates,
                                  const DetectorConfig& c) {
    // All patterns share one duration, so any present pattern reveals it.
    double afterSeconds = 0.0;
    for (const auto& r : rates)
        if (r.afterCount > 0) {
            afterSeconds = static_cast<double>(r.afterCount) / r.afterRate;
            break;
        }

    std::vector<Change> changes;
    for (const auto& r : rates) {
        const double ratio = (r.afterRate + c.epsilon) / (r.beforeRate + c.epsilon);
        if (r.beforeCount == 0) {
            const auto& level = templates[r.templateId].level;
            const bool severe = level == "ERROR" || level == "FATAL";
            if (r.afterCount >= (severe ? c.newMinSevereCount : c.newMinCount))
                changes.push_back({ChangeType::New, r, ratio});
            continue;
        }
        const double expected = r.beforeRate * afterSeconds;
        const bool steady = ratio >= c.spikeRatio && r.afterCount >= c.spikeMinCount;
        const bool burst =
            r.afterPeak >= c.spikeMinCount &&
            static_cast<double>(r.afterPeak) >=
                c.spikeRatio * static_cast<double>(std::max<std::size_t>(r.beforePeak, 1));

        if (steady || burst)
            changes.push_back({ChangeType::Spiked, r, ratio});
        else if (expected >= c.missingMinExpected &&
                 static_cast<double>(r.afterCount) <= c.missingMaxFraction * expected)
            changes.push_back({ChangeType::Missing, r, ratio});
    }
    return changes;
}

}  // namespace wb
