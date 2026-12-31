#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>

namespace wb {

// Counts events in the last windowMs. Timestamps must arrive in order.
class SlidingWindow {
public:
    explicit SlidingWindow(std::int64_t windowMs);

    std::size_t add(std::int64_t timestampMs);  // returns the current count
    std::size_t peak() const { return peak_; }

private:
    std::int64_t windowMs_;
    std::size_t peak_ = 0;
    std::deque<std::int64_t> times_;
};

}  // namespace wb
