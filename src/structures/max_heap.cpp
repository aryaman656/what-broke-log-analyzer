#include "structures/max_heap.h"

#include <utility>

namespace wb {
namespace {
// Higher score wins; equal scores go to the lower index.
bool above(const HeapItem& a, const HeapItem& b) {
    return a.score > b.score || (a.score == b.score && a.index < b.index);
}
}  // namespace

MaxHeap::MaxHeap(std::vector<HeapItem> items) : data_(std::move(items)) {
    for (std::size_t i = data_.size() / 2; i-- > 0;) siftDown(i);
}

void MaxHeap::push(HeapItem item) {
    data_.push_back(item);
    siftUp(data_.size() - 1);
}

HeapItem MaxHeap::pop() {
    const HeapItem result = data_.front();
    data_.front() = data_.back();
    data_.pop_back();
    if (!data_.empty()) siftDown(0);
    return result;
}

const HeapItem& MaxHeap::top() const { return data_.front(); }

void MaxHeap::siftUp(std::size_t i) {
    while (i > 0) {
        const std::size_t parent = (i - 1) / 2;
        if (!above(data_[i], data_[parent])) break;
        std::swap(data_[i], data_[parent]);
        i = parent;
    }
}

void MaxHeap::siftDown(std::size_t i) {
    while (true) {
        std::size_t best = i;
        for (std::size_t child = 2 * i + 1; child <= 2 * i + 2; ++child)
            if (child < data_.size() && above(data_[child], data_[best])) best = child;
        if (best == i) return;
        std::swap(data_[i], data_[best]);
        i = best;
    }
}

}  // namespace wb
