#include "simulator/fault_generator.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

namespace wb {
namespace {

std::string formatTime(std::int64_t ms) {
    using namespace std::chrono;
    const sys_time<milliseconds> point{milliseconds{ms}};
    const auto day = floor<days>(point);
    const year_month_day date{day};
    const hh_mm_ss time{point - day};
    char buf[40];
    std::snprintf(buf, sizeof buf, "%04d-%02u-%02uT%02d:%02d:%02d.%03dZ",
                  static_cast<int>(date.year()), static_cast<unsigned>(date.month()),
                  static_cast<unsigned>(date.day()), static_cast<int>(time.hours().count()),
                  static_cast<int>(time.minutes().count()),
                  static_cast<int>(time.seconds().count()),
                  static_cast<int>(time.subseconds().count()));
    return buf;
}

struct Event {
    std::int64_t time;
    std::string text;
};

void generate(std::ostream& out, const SimulatorConfig& c, std::mt19937& rng,
              std::optional<Scenario> fault) {
    // Modulo on mt19937 gives the same numbers on every compiler.
    const auto chance = [&](unsigned perThousand) { return rng() % 1000 < perThousand; };
    std::vector<Event> events;

    for (std::size_t i = 0; i < c.requests; ++i) {
        std::int64_t time = c.startMs + static_cast<std::int64_t>(i) * c.durationMs /
                                            static_cast<std::int64_t>(c.requests);
        const auto log = [&](const char* level, const char* service, const std::string& msg) {
            events.push_back({time, std::string(level) + ' ' + service + ' ' + msg});
            time += 1 + rng() % 40;
        };
        // Faults begin 5% of the way into the run.
        const bool active = fault && i >= c.requests / 20;
        const auto is = [&](Scenario s) { return active && *fault == s; };
        const std::string user = std::to_string(1 + rng() % 500);
        const std::string order = std::to_string(1000 + i);

        log("INFO", "auth", "User " + user + " logged in");
        if (chance(20)) log("WARN", "auth", "Authentication failed for user " + user);
        if (is(Scenario::AuthFailureSpike) && chance(400))
            for (int n = 0; n < 3; ++n)
                log("WARN", "auth", "Authentication failed for user " + user);

        log("INFO", "order", "Order " + order + " created");
        if (is(Scenario::DatabaseFailure) && chance(400)) {
            log("ERROR", "database",
                "Database connection timeout after " + std::to_string(3000 + rng() % 500) + " ms");
            continue;
        }

        if (chance(20)) log("WARN", "payment", "Retrying payment attempt=1");
        if (is(Scenario::PaymentRetryLoop) && chance(500))
            for (int n = 1; n <= 5; ++n)
                log("WARN", "payment", "Retrying payment attempt=" + std::to_string(n));
        log("INFO", "payment", "Payment succeeded for order " + order);

        unsigned slow = 5;
        if (is(Scenario::RisingLatency))
            slow += static_cast<unsigned>(600 * i / c.requests);
        if (chance(slow))
            log("WARN", "api", "Slow request took " + std::to_string(1000 + rng() % 4000) + " ms");

        if (!is(Scenario::MissingConfirmation))
            log("INFO", "order", "Order " + order + " confirmed");
    }

    std::stable_sort(events.begin(), events.end(),
                     [](const Event& a, const Event& b) { return a.time < b.time; });
    for (const auto& e : events) out << formatTime(e.time) << ' ' << e.text << '\n';
}

}  // namespace

FaultGenerator::FaultGenerator(SimulatorConfig config) : config_(config), rng_(config.seed) {}

void FaultGenerator::writeNormal(std::ostream& out) {
    rng_.seed(config_.seed);
    generate(out, config_, rng_, std::nullopt);
}

void FaultGenerator::writeFaulty(std::ostream& out, Scenario scenario) {
    rng_.seed(config_.seed + 1);
    generate(out, config_, rng_, scenario);
}

}  // namespace wb
