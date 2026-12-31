#pragma once
#include <cstdint>
#include <functional>
#include <istream>
#include <optional>
#include <string_view>

namespace wb {

// The string_views point into the line being read: copy them to keep them.
struct LogEntry {
    std::int64_t timestampMs;
    std::string_view level;
    std::string_view service;
    std::string_view message;
};

struct ReadStats {
    std::size_t parsed = 0;
    std::size_t malformed = 0;
};

std::optional<std::int64_t> parseTimestamp(std::string_view text);
std::optional<LogEntry> parseLine(std::string_view line);
ReadStats readLog(std::istream& in, const std::function<void(const LogEntry&)>& onEntry);

}  // namespace wb
