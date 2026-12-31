#pragma once
#include <string>
#include <vector>

#include "analysis/anomaly_scorer.h"
#include "parser/log_reader.h"

namespace wb {

struct Report {
    ReadStats before;
    ReadStats after;
    double processingMs = 0.0;
    std::vector<Anomaly> anomalies;  // already ranked
};

std::string toJson(const Report& report, const std::vector<LogTemplate>& templates);

// Returns false if the file cannot be written.
bool writeReport(const std::string& path, const std::string& json);

}  // namespace wb
