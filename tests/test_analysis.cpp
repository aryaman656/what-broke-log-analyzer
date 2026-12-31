
#include <gtest/gtest.h>
#include <stdexcept>

#include "analysis/event_counter.h"
#include "analysis/frequency_analyzer.h"
#include "analysis/change_detector.h"
#include "analysis/anomaly_scorer.h"

namespace wb {

// EVENT COUNTER

TEST(EventCounterTest, RecordsEvents) {
    EventCounter counter(1000);

    counter.record(0, "INFO", 1000);
    counter.record(0, "ERROR", 2000);

    EXPECT_EQ(counter.patterns().at(0).total, 2);
    EXPECT_EQ(counter.bySeverity().at("INFO"), 1);
    EXPECT_EQ(counter.bySeverity().at("ERROR"), 1);
}

TEST(EventCounterTest, TracksDuration) {
    EventCounter counter(1000);

    counter.record(0, "INFO", 1000);
    counter.record(1, "INFO", 5000);

    EXPECT_EQ(counter.durationMs(), 4000);
}

TEST(EventCounterTest, RejectsInvalidInterval) {
    EXPECT_THROW(EventCounter(0), std::invalid_argument);
}

// FREQUENCY ANALYZER

TEST(FrequencyAnalyzerTest, CalculatesPatternRates) {
    EventCounter before(1000);
    EventCounter after(1000);

    before.record(0, "INFO", 1000);
    before.record(0, "INFO", 2000);

    after.record(0, "INFO", 1000);
    after.record(0, "INFO", 2000);
    after.record(0, "INFO", 3000);

    auto result = analyzeFrequencies(before, after);

    ASSERT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].templateId, 0);
    EXPECT_EQ(result[0].beforeCount, 2);
    EXPECT_EQ(result[0].afterCount, 3);
}

TEST(FrequencyAnalyzerTest, DetectsNewPattern) {
    EventCounter before(1000);
    EventCounter after(1000);

    after.record(0, "INFO", 1000);
    after.record(0, "INFO", 2000);
    after.record(0, "INFO", 3000);

    auto rates = analyzeFrequencies(before, after);

    std::vector<LogTemplate> templates(1);
    templates[0].level = "INFO";

    auto changes = detectChanges(rates, templates);

    ASSERT_EQ(changes.size(), 1);
    EXPECT_EQ(changes[0].type, ChangeType::New);
}

// CHANGE DETECTOR

TEST(ChangeDetectorTest, DetectsSevereNewPattern) {
    PatternRate rate;
    rate.templateId = 0;
    rate.afterCount = 1;
    rate.afterRate = 1.0;

    std::vector<LogTemplate> templates(1);
    templates[0].level = "ERROR";

    DetectorConfig config;
    auto changes = detectChanges({rate}, templates, config);

    ASSERT_EQ(changes.size(), 1);
    EXPECT_EQ(changes[0].type, ChangeType::New);
}

TEST(ChangeDetectorTest, DetectsMissingPattern) {
    PatternRate missing;
    missing.templateId = 0;
    missing.beforeCount = 100;
    missing.afterCount = 0;
    missing.beforeRate = 10.0;

    PatternRate reference;
    reference.templateId = 1;
    reference.afterCount = 100;
    reference.afterRate = 10.0;

    DetectorConfig config;
    config.missingMinExpected = 10;
    config.newMinCount = 1000;

    std::vector<LogTemplate> templates(2);

    auto changes = detectChanges(
        {missing, reference}, templates, config);

    ASSERT_EQ(changes.size(), 1);
    EXPECT_EQ(changes[0].type, ChangeType::Missing);
}
// ANOMALY SCORER

TEST(AnomalyScorerTest, CalculatesSeverityWeight) {
    EXPECT_DOUBLE_EQ(severityWeight("FATAL"), 1.0);
    EXPECT_DOUBLE_EQ(severityWeight("ERROR"), 0.85);
    EXPECT_DOUBLE_EQ(severityWeight("INFO"), 0.4);
}

TEST(AnomalyScorerTest, NewAnomalyGetsPositiveScore) {
    Change change{};
    change.type = ChangeType::New;
    change.rate.afterCount = 100;

    auto anomaly = scoreChange(change, "ERROR");

    EXPECT_GT(anomaly.score, 0.0);
    EXPECT_LE(anomaly.score, 100.0);
}

TEST(AnomalyScorerTest, ReturnsTopAnomalies) {
    std::vector<Anomaly> anomalies(3);

    anomalies[0].score = 20;
    anomalies[1].score = 90;
    anomalies[2].score = 50;

    auto result = topAnomalies(anomalies, 2);

    ASSERT_EQ(result.size(), 2);
    EXPECT_DOUBLE_EQ(result[0].score, 90);
    EXPECT_DOUBLE_EQ(result[1].score, 50);
}

TEST(AnomalyScorerTest, HandlesZeroRequestedResults) {
    std::vector<Anomaly> anomalies(2);

    EXPECT_TRUE(topAnomalies(anomalies, 0).empty());
}

} // namespace wb
