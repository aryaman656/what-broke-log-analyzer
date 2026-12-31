#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "parser/log_reader.h"
#include "parser/log_masker.h"

namespace wb {

struct DrainConfig {
    std::size_t prefixDepth = 2;      // leading tokens used to walk the tree
    double similarity = 0.6;          // minimum share of matching tokens
    std::size_t maxChildren = 100;    // limits tree growth
};

struct LogTemplate {
    std::string level;
    std::string service;
    std::vector<std::string> tokens;
    std::string text() const;
};

struct ParseResult {
    std::size_t templateId;
    std::vector<std::string> params;  // values found by the masker
};

class DrainParser {
public:
    explicit DrainParser(DrainConfig config = {}) : config_(config) {}
    ParseResult add(const LogEntry& entry);
    const std::vector<LogTemplate>& templates() const { return templates_; }

private:
    struct Node {
        std::unordered_map<std::string, std::unique_ptr<Node>> children;
        std::vector<std::size_t> groups;  // used only at leaves
    };

    Node& findLeaf(const LogEntry& entry, const std::vector<std::string>& tokens);
    // Returns a score in [0,1], or -1 if a protected word differs.
    static double match(const std::vector<std::string>& pattern,
                        const std::vector<std::string>& tokens);

    DrainConfig config_;
    Node root_;
    std::vector<LogTemplate> templates_;
};

}  // namespace wb
