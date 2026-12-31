#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace wb {

inline constexpr std::string_view kWildcard = "<*>";

struct MaskedMessage {
    std::vector<std::string> tokens;
    std::vector<std::string> params;  // the values that were replaced
};

MaskedMessage maskMessage(std::string_view message);

// True if the token at i changes the meaning and must never become a wildcard.
bool isProtected(const std::vector<std::string>& tokens, std::size_t i);

}  // namespace wb
