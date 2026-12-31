#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>

namespace wb {

struct PatternStats {
    std::size_t total = 0;
    std::int64_t firstSeenMs = 0;
    std::int64_t lastSeenMs = 0;
    std::map<std::int64_t, std::size_t> buckets;  // interval number -> count
};

// Use one counter for the before file and another for the after file.
class EventCounter {
public:
    explicit EventCounter(std::int64_t intervalMs);

    void record(std::size_t templateId, std::string_view level, std::int64_t timestampMs);

    const std::unordered_map<std::size_t, PatternStats>& patterns() const { return patterns_; }
    const std::unordered_map<std::string, std::size_t>& bySeverity() const { return severity_; }
    std::int64_t durationMs() const;  // last timestamp minus first
    std::int64_t intervalMs() const { return intervalMs_; }

private:
    std::int64_t intervalMs_;
    std::int64_t minMs_ = 0;
    std::int64_t maxMs_ = 0;
    bool empty_ = true;
    std::unordered_map<std::size_t, PatternStats> patterns_;
    std::unordered_map<std::string, std::size_t> severity_;
};

}  // namespace wb
