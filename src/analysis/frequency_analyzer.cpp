#include "analysis/frequency_analyzer.h"

#include <algorithm>
#include <map>

namespace wb {
namespace {

// Very short files are treated as lasting one second.
double seconds(const EventCounter& c) {
    return static_cast<double>(std::max<std::int64_t>(c.durationMs(), 1000)) / 1000.0;
}

std::size_t intervalCount(const EventCounter& c) {
    if (c.patterns().empty()) return 0;
    std::int64_t lo = c.patterns().begin()->second.buckets.begin()->first;
    std::int64_t hi = lo;
    for (const auto& [id, p] : c.patterns()) {
        lo = std::min(lo, p.buckets.begin()->first);
        hi = std::max(hi, p.buckets.rbegin()->first);
    }
    return static_cast<std::size_t>(hi - lo + 1);
}

}  // namespace

std::vector<PatternRate> analyzeFrequencies(const EventCounter& before,
                                            const EventCounter& after) {
    std::map<std::size_t, PatternRate> all;  // ordered, so output is repeatable

    for (const auto& [id, p] : before.patterns()) {
        auto& r = all[id];
        r.beforeCount = p.total;
        r.beforeRate = static_cast<double>(p.total) / seconds(before);
        for (const auto& [bucket, n] : p.buckets) r.beforePeak = std::max(r.beforePeak, n);
    }
    for (const auto& [id, p] : after.patterns()) {
        auto& r = all[id];
        r.afterCount = p.total;
        r.afterRate = static_cast<double>(p.total) / seconds(after);
        r.firstSeenAfterMs = p.firstSeenMs;
        const double usual =
            r.beforeRate * static_cast<double>(after.intervalMs()) / 1000.0;
        for (const auto& [bucket, n] : p.buckets) {
            r.afterPeak = std::max(r.afterPeak, n);
            if (static_cast<double>(n) > usual) ++r.affectedIntervals;
        }
    }

    std::vector<PatternRate> result;
    result.reserve(all.size());
    const std::size_t total = intervalCount(after);
    for (auto& [id, r] : all) {
        r.templateId = id;
        r.totalIntervals = total;
        result.push_back(r);
    }
    return result;
}

}  // namespace wb
