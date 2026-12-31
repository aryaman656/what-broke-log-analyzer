#include "structures/count_min_sketch.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace wb {

CountMinSketch::CountMinSketch(std::size_t width, std::size_t depth, std::uint64_t seed)
    : width_(width), depth_(depth), seed_(seed), table_(width * depth, 0) {
    if (width == 0 || depth == 0) throw std::invalid_argument("sketch size must be positive");
}

// Seeded FNV-1a followed by a bit mixer, with a different seed per row.
std::size_t CountMinSketch::cell(std::string_view key, std::size_t row) const {
    std::uint64_t h = 1469598103934665603ULL ^ (seed_ + row * 0x9E3779B97F4A7C15ULL);
    for (const unsigned char c : key) h = (h ^ c) * 1099511628211ULL;
    h ^= h >> 33;
    h *= 0xFF51AFD7ED558CCDULL;
    h ^= h >> 33;
    return row * width_ + static_cast<std::size_t>(h % width_);
}

void CountMinSketch::add(std::string_view key, std::uint64_t count) {
    for (std::size_t row = 0; row < depth_; ++row) table_[cell(key, row)] += count;
}

std::uint64_t CountMinSketch::estimate(std::string_view key) const {
    auto result = std::numeric_limits<std::uint64_t>::max();
    for (std::size_t row = 0; row < depth_; ++row)
        result = std::min(result, table_[cell(key, row)]);
    return result;
}

}  // namespace wb
