#include "parser/log_reader.h"

#include <charconv>
#include <chrono>
#include <string>

namespace wb {
namespace {

bool readInt(std::string_view s, std::size_t pos, std::size_t len, int& out) {
    const char* first = s.data() + pos;
    auto [ptr, ec] = std::from_chars(first, first + len, out);
    return ec == std::errc{} && ptr == first + len && out >= 0;
}

// Removes and returns the next space-separated field.
std::string_view nextField(std::string_view& s) {
    const auto end = s.find(' ');
    const auto field = s.substr(0, end);
    s.remove_prefix(end == std::string_view::npos ? s.size() : end + 1);
    return field;
}

}  // namespace

// Expects exactly YYYY-MM-DDTHH:MM:SS.mmmZ (UTC).
std::optional<std::int64_t> parseTimestamp(std::string_view t) {
    using namespace std::chrono;
    if (t.size() != 24 || t[4] != '-' || t[7] != '-' || t[10] != 'T' ||
        t[13] != ':' || t[16] != ':' || t[19] != '.' || t[23] != 'Z')
        return std::nullopt;

    int y, mo, d, h, mi, s, ms;
    if (!readInt(t, 0, 4, y) || !readInt(t, 5, 2, mo) || !readInt(t, 8, 2, d) ||
        !readInt(t, 11, 2, h) || !readInt(t, 14, 2, mi) || !readInt(t, 17, 2, s) ||
        !readInt(t, 20, 3, ms))
        return std::nullopt;

    const year_month_day date{year{y}, month{static_cast<unsigned>(mo)},
                              day{static_cast<unsigned>(d)}};
    if (!date.ok() || h > 23 || mi > 59 || s > 59) return std::nullopt;

    const auto point = sys_days{date} + hours{h} + minutes{mi} + seconds{s} + milliseconds{ms};
    return duration_cast<milliseconds>(point.time_since_epoch()).count();
}

std::optional<LogEntry> parseLine(std::string_view line) {
    if (line.starts_with("\xEF\xBB\xBF")) line.remove_prefix(3);  // Windows BOM
    if (line.ends_with('\r')) line.remove_suffix(1);

    const auto time = parseTimestamp(nextField(line));
    const auto level = nextField(line);
    const auto service = nextField(line);
    const bool knownLevel = level == "DEBUG" || level == "INFO" || level == "WARN" ||
                            level == "ERROR" || level == "FATAL";
    if (!time || !knownLevel || service.empty() ||
        line.find_first_not_of(" \t") == std::string_view::npos)
        return std::nullopt;

    return LogEntry{*time, level, service, line};
}

ReadStats readLog(std::istream& in, const std::function<void(const LogEntry&)>& onEntry) {
    ReadStats stats;
    std::string line;  // reused, so most lines need no new allocation
    while (std::getline(in, line)) {
        if (const auto entry = parseLine(line)) {
            ++stats.parsed;
            onEntry(*entry);
        } else {
            ++stats.malformed;
        }
    }
    return stats;
}

}  // namespace wb
