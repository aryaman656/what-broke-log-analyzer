#pragma once
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <random>

namespace wb {

enum class Scenario {
    DatabaseFailure,
    PaymentRetryLoop,
    MissingConfirmation,
    AuthFailureSpike,
    RisingLatency
};

struct SimulatorConfig {
    std::uint32_t seed = 42;
    std::size_t requests = 2000;
    std::int64_t startMs = 1'798'624'800'000;  // 2026-12-30T10:00:00Z
    std::int64_t durationMs = 600'000;
};

class FaultGenerator {
public:
    explicit FaultGenerator(SimulatorConfig config = {});

    void writeNormal(std::ostream& out);
    void writeFaulty(std::ostream& out, Scenario scenario);

private:
    SimulatorConfig config_;
    std::mt19937 rng_;
};

}  // namespace wb
