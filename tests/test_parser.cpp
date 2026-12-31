#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <vector>

#include "parser/log_reader.h"
#include "parser/log_masker.h"
#include "parser/drain_parser.h"

namespace {

// ---------------- LOG READER TESTS ----------------

TEST(LogReaderTest, ParsesValidTimestamp) {
    auto result = wb::parseTimestamp("1970-01-01T00:00:00.000Z");

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 0);
}

TEST(LogReaderTest, ParsesMilliseconds) {
    auto result = wb::parseTimestamp("1970-01-01T00:00:01.250Z");

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 1250);
}

TEST(LogReaderTest, RejectsInvalidTimestamp) {
    EXPECT_FALSE(wb::parseTimestamp("2026-13-40T25:70:70.000Z"));
    EXPECT_FALSE(wb::parseTimestamp("invalid timestamp"));
}

TEST(LogReaderTest, ParsesValidLogLine) {
    auto result = wb::parseLine(
        "2026-12-30T10:00:00.000Z INFO auth User 101 logged in");

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->level, "INFO");
    EXPECT_EQ(result->service, "auth");
    EXPECT_EQ(std::string(result->message), "User 101 logged in");
}

TEST(LogReaderTest, RejectsUnknownLogLevel) {
    auto result = wb::parseLine(
        "2026-12-30T10:00:00.000Z TRACE auth User 101 logged in");

    EXPECT_FALSE(result.has_value());
}

TEST(LogReaderTest, CountsParsedAndMalformedLines) {
    std::istringstream input(
        "2026-12-30T10:00:00.000Z INFO auth User 101 logged in\n"
        "invalid log line\n"
        "2026-12-30T10:00:02.000Z ERROR database Connection failed\n");

    std::vector<std::string> messages;

    auto stats = wb::readLog(input, [&](const wb::LogEntry& entry) {
        messages.emplace_back(entry.message);
    });

    EXPECT_EQ(stats.parsed, 2);
    EXPECT_EQ(stats.malformed, 1);
    EXPECT_EQ(messages.size(), 2);
}

TEST(LogReaderTest, HandlesWindowsBOMAndCarriageReturn) {
    auto result = wb::parseLine(
        "\xEF\xBB\xBF" "2026-12-30T10:00:00.000Z INFO auth User logged in\r");

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->service, "auth");
    EXPECT_EQ(result->message, "User logged in");
}
// ---------------- LOG MASKER TESTS ----------------

TEST(LogMaskerTest, MasksNumericValues) {
    auto result = wb::maskMessage("User 101 logged in");

    ASSERT_EQ(result.tokens.size(), 4);
    EXPECT_EQ(result.tokens[1], "<*>");
    ASSERT_EQ(result.params.size(), 1);
    EXPECT_EQ(result.params[0], "101");
}

TEST(LogMaskerTest, PreservesImportantStatusCodes) {
    auto result = wb::maskMessage("Request id=123 status=500");

    ASSERT_EQ(result.tokens.size(), 3);
    EXPECT_EQ(result.tokens[1], "id=<*>");
    EXPECT_EQ(result.tokens[2], "status=500");
}

TEST(LogMaskerTest, PreservesImportantWords) {
    std::vector<std::string> tokens = {"connection", "failed"};

    EXPECT_TRUE(wb::isProtected(tokens, 1));
}

// ---------------- DRAIN PARSER TESTS ----------------

TEST(DrainParserTest, GroupsSimilarMessages) {
    wb::DrainParser parser;

    wb::LogEntry first{
        0, "ERROR", "database",
        "Database connection timeout after 120 ms"
    };

    wb::LogEntry second{
        1000, "ERROR", "database",
        "Database connection timeout after 250 ms"
    };

    auto result1 = parser.add(first);
    auto result2 = parser.add(second);

    EXPECT_EQ(result1.templateId, result2.templateId);
    ASSERT_EQ(parser.templates().size(), 1);
    EXPECT_EQ(
        parser.templates()[0].text(),
        "Database connection timeout after <*> ms"
    );
}

TEST(DrainParserTest, SeparatesDifferentServices) {
    wb::DrainParser parser;

    wb::LogEntry first{
        0, "ERROR", "database", "Connection failed for user 101"
    };

    wb::LogEntry second{
        1000, "ERROR", "auth", "Connection failed for user 102"
    };

    parser.add(first);
    parser.add(second);

    EXPECT_EQ(parser.templates().size(), 2);
}

TEST(DrainParserTest, ProtectsMeaningfulWordDifferences) {
    wb::DrainParser parser;

    wb::LogEntry first{
        0, "INFO", "database", "Database connection failed for user 101"
    };

    wb::LogEntry second{
        1000, "INFO", "database", "Database connection succeeded for user 102"
    };

    parser.add(first);
    parser.add(second);

    EXPECT_EQ(parser.templates().size(), 2);
}

}  // namespace
