#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace wb {

// Approximate counter. Estimates may be too high, never too low.
class CountMinSketch {
public:
    CountMinSketch(std::size_t width, std::size_t depth, std::uint64_t seed = 42);

    void add(std::string_view key, std::uint64_t count = 1);
    std::uint64_t estimate(std::string_view key) const;
    std::size_t memoryBytes() const { return table_.size() * sizeof(std::uint64_t); }

private:
    std::size_t cell(std::string_view key, std::size_t row) const;

    std::size_t width_;
    std::size_t depth_;
    std::uint64_t seed_;
    std::vector<std::uint64_t> table_;  // depth_ rows of width_ cells
};

}  // namespace wb
