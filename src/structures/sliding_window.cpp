#include "structures/sliding_window.h"

#include <algorithm>
#include <stdexcept>

namespace wb {

SlidingWindow::SlidingWindow(std::int64_t windowMs) : windowMs_(windowMs) {
    if (windowMs <= 0) throw std::invalid_argument("window must be positive");
}

std::size_t SlidingWindow::add(std::int64_t timestampMs) {
    // A slightly late line is treated as arriving now.
    if (!times_.empty()) timestampMs = std::max(timestampMs, times_.back());
    times_.push_back(timestampMs);
    while (times_.front() <= timestampMs - windowMs_) times_.pop_front();
    peak_ = std::max(peak_, times_.size());
    return times_.size();
}

}  // namespace wb
