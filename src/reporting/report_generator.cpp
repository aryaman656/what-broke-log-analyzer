#include "reporting/report_generator.h"

#include <fstream>

#include "reporting/json_writer.h"

namespace wb {
namespace {

std::int64_t whole(std::size_t n) { return static_cast<std::int64_t>(n); }

void writeStats(JsonWriter& j, std::string_view name, const ReadStats& s) {
    j.key(name);
    j.beginObject();
    j.key("parsed"); j.value(whole(s.parsed));
    j.key("malformed"); j.value(whole(s.malformed));
    j.endObject();
}

}  // namespace

std::string toJson(const Report& report, const std::vector<LogTemplate>& templates) {
    JsonWriter j;
    j.beginObject();
    writeStats(j, "before", report.before);
    writeStats(j, "after", report.after);
    j.key("processingMs"); j.value(report.processingMs);
    j.key("anomalies");
    j.beginArray();
    for (const auto& a : report.anomalies) {
        const PatternRate& r = a.change.rate;
        const LogTemplate& t = templates[r.templateId];
        const ChangeType type = a.change.type;
        j.beginObject();
        j.key("type");
        j.value(type == ChangeType::New ? "NEW"
                : type == ChangeType::Spiked ? "SPIKED" : "MISSING");
        j.key("level"); j.value(t.level);
        j.key("service"); j.value(t.service);
        j.key("template"); j.value(t.text());
        j.key("score"); j.value(a.score);
        if (type != ChangeType::New) { j.key("ratio"); j.value(a.change.ratio); }
        j.key("beforeCount"); j.value(whole(r.beforeCount));
        j.key("afterCount"); j.value(whole(r.afterCount));
        j.key("beforeRate"); j.value(r.beforeRate);
        j.key("afterRate"); j.value(r.afterRate);
        j.key("beforePeak"); j.value(whole(r.beforePeak));
        j.key("afterPeak"); j.value(whole(r.afterPeak));
        if (r.afterCount > 0) { j.key("firstSeenAfterMs"); j.value(r.firstSeenAfterMs); }
        j.endObject();
    }
    j.endArray();
    j.endObject();
    return j.str();
}

bool writeReport(const std::string& path, const std::string& json) {
    std::ofstream out(path, std::ios::binary);
    out << json << '\n';
    out.flush();
    return out.good();
}

}  // namespace wb
