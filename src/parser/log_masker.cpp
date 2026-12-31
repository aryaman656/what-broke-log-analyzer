#include "parser/log_masker.h"

#include <algorithm>
#include <cctype>
#include <unordered_set>

namespace wb {
namespace {

std::string lower(std::string_view s) {
    std::string out(s);
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

constexpr std::string_view kPunct = "()[]{},;:.\"'";

std::string_view trimPunct(std::string_view s) {
    const auto first = s.find_first_not_of(kPunct);
    if (first == std::string_view::npos) return {};
    return s.substr(first, s.find_last_not_of(kPunct) - first + 1);
}

bool isCodeKey(std::string_view word) {
    const auto w = lower(trimPunct(word));
    return w == "status" || w == "code" || w == "error";
}

bool isVariable(std::string_view s) {
    const bool hasDigit = std::any_of(s.begin(), s.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
    const bool isEmail = s.find('@') != std::string_view::npos;
    return hasDigit || isEmail;
}

}  // namespace

MaskedMessage maskMessage(std::string_view message) {
    MaskedMessage out;
    std::size_t pos = 0;
    while ((pos = message.find_first_not_of(" \t", pos)) != std::string_view::npos) {
        auto end = message.find_first_of(" \t", pos);
        if (end == std::string_view::npos) end = message.size();
        const auto token = message.substr(pos, end - pos);
        pos = end;

        // For key=value, only the value may be masked.
        const auto eq = token.find('=');
        const bool hasKey = eq != std::string_view::npos;
        const auto value = trimPunct(hasKey ? token.substr(eq + 1) : token);
        const bool isCode = hasKey ? isCodeKey(token.substr(0, eq))
                                   : !out.tokens.empty() && isCodeKey(out.tokens.back());

        if (value.empty() || isCode || !isVariable(value)) {
            out.tokens.emplace_back(token);
            continue;
        }
        const auto start = static_cast<std::size_t>(value.data() - token.data());
        std::string masked(token.substr(0, start));  // keeps "key=" and brackets
        masked += kWildcard;
        masked += token.substr(start + value.size());
        out.params.emplace_back(value);
        out.tokens.push_back(std::move(masked));
    }
    return out;
}

bool isProtected(const std::vector<std::string>& tokens, std::size_t i) {
    static const std::unordered_set<std::string> words = {
        "fail", "failed", "failure", "success", "succeeded", "successful",
        "timeout", "error", "denied", "rejected", "accepted", "approved",
        "confirmed", "cancelled", "connected", "disconnected", "started",
        "stopped", "not"};
    const std::string_view token = tokens[i];
    if (words.contains(lower(trimPunct(token)))) return true;
    const auto eq = token.find('=');
    if (eq != std::string_view::npos && isCodeKey(token.substr(0, eq))) return true;
    return i > 0 && isCodeKey(tokens[i - 1]);
}

}  // namespace wb
