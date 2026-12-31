#include "parser/drain_parser.h"

#include <algorithm>

namespace wb {

std::string LogTemplate::text() const {
    std::string out;
    for (const auto& t : tokens) {
        if (!out.empty()) out += ' ';
        out += t;
    }
    return out;
}

// Tree: root -> (service, level, token count) -> first tokens -> leaf.
DrainParser::Node& DrainParser::findLeaf(const LogEntry& e, const std::vector<std::string>& tokens) {
    std::string group(e.service);
    group += ' ';
    group += e.level;
    group += ' ';
    group += std::to_string(tokens.size());

    auto& first = root_.children[group];
    if (!first) first = std::make_unique<Node>();
    Node* node = first.get();

    const std::size_t depth = std::min(config_.prefixDepth, tokens.size());
    for (std::size_t i = 0; i < depth; ++i) {
        std::string key = tokens[i];
        if (key.find(kWildcard) != std::string::npos ||
            (!node->children.contains(key) && node->children.size() >= config_.maxChildren))
            key = kWildcard;
        auto& child = node->children[key];
        if (!child) child = std::make_unique<Node>();
        node = child.get();
    }
    return *node;
}

double DrainParser::match(const std::vector<std::string>& pattern,
                    const std::vector<std::string>& tokens) {
    std::size_t same = 0;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (pattern[i] == tokens[i]) {
            ++same;
            continue;
        }
        if (isProtected(pattern, i) || isProtected(tokens, i)) return -1.0;
        if (pattern[i] == kWildcard) ++same;
    }
    return static_cast<double>(same) / static_cast<double>(tokens.size());
}

ParseResult DrainParser::add(const LogEntry& entry) {
    MaskedMessage msg = maskMessage(entry.message);
    Node& leaf = findLeaf(entry, msg.tokens);

    double best = -1.0;
    std::size_t bestId = 0;
    for (const std::size_t id : leaf.groups) {
        const double score = match(templates_[id].tokens, msg.tokens);
        if (score > best) {
            best = score;
            bestId = id;
        }
    }

    if (best >= 0.0 && best >= config_.similarity) {
        auto& pattern = templates_[bestId].tokens;
        for (std::size_t i = 0; i < pattern.size(); ++i)
            if (pattern[i] != msg.tokens[i]) pattern[i] = kWildcard;
        return {bestId, std::move(msg.params)};
    }

    const std::size_t id = templates_.size();
    templates_.push_back({std::string(entry.level), std::string(entry.service),
                          std::move(msg.tokens)});
    leaf.groups.push_back(id);
    return {id, std::move(msg.params)};
}

}  // namespace wb
