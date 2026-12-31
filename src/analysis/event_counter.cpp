#include "analysis/event_counter.h"

#include <algorithm>
#include <stdexcept>

namespace wb {

EventCounter::EventCounter(std::int64_t intervalMs) : intervalMs_(intervalMs) {
    if (intervalMs <= 0) throw std::invalid_argument("interval must be positive");
}

void EventCounter::record(std::size_t templateId, std::string_view level,
                          std::int64_t timestampMs) {
    auto& p = patterns_[templateId];
    if (p.total == 0) p.firstSeenMs = p.lastSeenMs = timestampMs;
    p.firstSeenMs = std::min(p.firstSeenMs, timestampMs);
    p.lastSeenMs = std::max(p.lastSeenMs, timestampMs);
    ++p.total;
    ++p.buckets[timestampMs / intervalMs_];
    ++severity_[std::string(level)];

    if (empty_) minMs_ = maxMs_ = timestampMs;
    empty_ = false;
    minMs_ = std::min(minMs_, timestampMs);
    maxMs_ = std::max(maxMs_, timestampMs);
}

std::int64_t EventCounter::durationMs() const { return maxMs_ - minMs_; }

}  // namespace wb
