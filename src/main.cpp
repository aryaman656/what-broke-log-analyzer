#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <unordered_map>

#include "analysis/anomaly_scorer.h"
#include "reporting/report_generator.h"
#include "simulator/fault_generator.h"
#include "structures/sliding_window.h"

namespace {

using Options = std::map<std::string, std::string>;
using Windows = std::unordered_map<std::size_t, wb::SlidingWindow>;

const char* kUsage =
    "Usage:\n"
    "  whatbroke <before.log> <after.log> [--window sec] [--top k] [--json file]\n"
    "            [--similarity x] [--spike-ratio x] [--spike-min n] [--new-min n]\n"
    "            [--missing-min n]\n"
    "  whatbroke simulate <database|retry|missing|auth|latency> <folder>\n"
    "            [--seed n] [--requests n]\n";

double number(const Options& o, const std::string& name, double fallback) {
    const auto it = o.find(name);
    if (it == o.end()) return fallback;
    const double v = std::stod(it->second);
    if (!(v > 0)) throw std::invalid_argument(name + " must be positive");
    return v;
}

std::size_t whole(const Options& o, const std::string& name, std::size_t fallback) {
    return static_cast<std::size_t>(number(o, name, static_cast<double>(fallback)));
}

wb::ReadStats load(const std::string& path, wb::DrainParser& parser,
                   wb::EventCounter& counter, Windows& windows) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open " + path);
    const auto stats = wb::readLog(in, [&](const wb::LogEntry& e) {
        const auto id = parser.add(e).templateId;
        counter.record(id, e.level, e.timestampMs);
        windows.try_emplace(id, counter.intervalMs()).first->second.add(e.timestampMs);
    });
    if (stats.parsed == 0) throw std::runtime_error("no valid log lines in " + path);
    return stats;
}

void simulate(const std::string& name, const std::filesystem::path& dir, const Options& o) {
    const std::map<std::string, wb::Scenario> scenarios{
        {"database", wb::Scenario::DatabaseFailure},
        {"retry", wb::Scenario::PaymentRetryLoop},
        {"missing", wb::Scenario::MissingConfirmation},
        {"auth", wb::Scenario::AuthFailureSpike},
        {"latency", wb::Scenario::RisingLatency}};
    const auto it = scenarios.find(name);
    if (it == scenarios.end()) throw std::invalid_argument("unknown scenario " + name);

    wb::SimulatorConfig config;
    config.seed = static_cast<std::uint32_t>(whole(o, "--seed", config.seed));
    config.requests = whole(o, "--requests", config.requests);

    std::filesystem::create_directories(dir);
    std::ofstream normal(dir / "normal.log"), faulty(dir / "faulty.log");
    if (!normal || !faulty) throw std::runtime_error("cannot write to " + dir.string());
    wb::FaultGenerator generator(config);
    generator.writeNormal(normal);
    generator.writeFaulty(faulty, it->second);
    std::cout << "Wrote normal.log and faulty.log to " << dir.string() << '\n';
}

void analyze(const std::string& beforePath, const std::string& afterPath, const Options& o) {
    const auto start = std::chrono::steady_clock::now();
    const auto windowMs = static_cast<std::int64_t>(number(o, "--window", 60) * 1000);

    wb::DrainConfig drain;
    drain.similarity = number(o, "--similarity", drain.similarity);
    wb::DrainParser parser(drain);
    wb::EventCounter before(windowMs), after(windowMs);
    Windows beforeWindows, afterWindows;

    wb::Report report;
    report.before = load(beforePath, parser, before, beforeWindows);
    report.after = load(afterPath, parser, after, afterWindows);

    auto rates = wb::analyzeFrequencies(before, after);
    for (auto& r : rates) {  // use true sliding peaks instead of fixed intervals
        if (const auto it = beforeWindows.find(r.templateId); it != beforeWindows.end())
            r.beforePeak = it->second.peak();
        if (const auto it = afterWindows.find(r.templateId); it != afterWindows.end())
            r.afterPeak = it->second.peak();
    }

    wb::DetectorConfig config;
    config.spikeRatio = number(o, "--spike-ratio", config.spikeRatio);
    config.spikeMinCount = whole(o, "--spike-min", config.spikeMinCount);
    config.newMinCount = whole(o, "--new-min", config.newMinCount);
    config.missingMinExpected = number(o, "--missing-min", config.missingMinExpected);

    std::vector<wb::Anomaly> anomalies;
    for (const auto& change : wb::detectChanges(rates, parser.templates(), config))
        anomalies.push_back(
            wb::scoreChange(change, parser.templates()[change.rate.templateId].level));
    report.anomalies = wb::topAnomalies(anomalies, whole(o, "--top", 10));
    report.processingMs = std::chrono::duration<double, std::milli>(
                              std::chrono::steady_clock::now() - start).count();

    std::printf("%zu + %zu lines, %.1f ms, %zu anomalies shown\n", report.before.parsed,
                report.after.parsed, report.processingMs, report.anomalies.size());
    for (const auto& a : report.anomalies) {
        const auto& t = parser.templates()[a.change.rate.templateId];
        const char* type = a.change.type == wb::ChangeType::New ? "NEW"
                           : a.change.type == wb::ChangeType::Spiked ? "SPIKED" : "MISSING";
        std::printf("%5.1f  %-7s  %5zu -> %-5zu  %s  %s\n", a.score, type,
                    a.change.rate.beforeCount, a.change.rate.afterCount,
                    t.service.c_str(), t.text().c_str());
    }

    if (const auto it = o.find("--json"); it != o.end()) {
        if (!wb::writeReport(it->second, wb::toJson(report, parser.templates())))
            throw std::runtime_error("cannot write " + it->second);
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        std::vector<std::string> args;
        Options options;
        for (int i = 1; i < argc; ++i) {
            const std::string a = argv[i];
            if (a.starts_with("--")) {
                if (i + 1 >= argc) throw std::invalid_argument(a + " needs a value");
                options[a] = argv[++i];
            } else {
                args.push_back(a);
            }
        }
        if (args.size() == 3 && args[0] == "simulate") {
            simulate(args[1], args[2], options);
        } else if (args.size() == 2) {
            analyze(args[0], args[1], options);
        } else {
            std::cerr << kUsage;
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
