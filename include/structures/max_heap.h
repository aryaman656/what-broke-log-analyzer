#pragma once
#include <cstddef>
#include <vector>

namespace wb {

struct HeapItem {
    double score;
    std::size_t index;  // position of the anomaly in the caller's list
};

class MaxHeap {
public:
    MaxHeap() = default;
    explicit MaxHeap(std::vector<HeapItem> items);  // builds in O(n)

    void push(HeapItem item);        // O(log n)
    HeapItem pop();                  // O(log n), heap must not be empty
    const HeapItem& top() const;     // O(1), heap must not be empty
    bool empty() const { return data_.empty(); }
    std::size_t size() const { return data_.size(); }

private:
    void siftUp(std::size_t i);
    void siftDown(std::size_t i);

    std::vector<HeapItem> data_;
};

}  // namespace wb
