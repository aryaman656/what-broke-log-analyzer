
#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

#include "structures/max_heap.h"
#include "structures/count_min_sketch.h"
#include "structures/sliding_window.h"

namespace wb {

// ---------------- MAX HEAP TESTS ----------------

TEST(MaxHeapTest, StartsEmpty) {
    MaxHeap heap;
    EXPECT_TRUE(heap.empty());
    EXPECT_EQ(heap.size(), 0);
}

TEST(MaxHeapTest, PushAndPopInPriorityOrder) {
    MaxHeap heap;

    heap.push({10.0, 1});
    heap.push({30.0, 2});
    heap.push({20.0, 3});

    EXPECT_EQ(heap.top().score, 30.0);
    EXPECT_EQ(heap.pop().score, 30.0);
    EXPECT_EQ(heap.pop().score, 20.0);
    EXPECT_EQ(heap.pop().score, 10.0);
    EXPECT_TRUE(heap.empty());
}

TEST(MaxHeapTest, LowerIndexWinsWhenScoresAreEqual) {
    MaxHeap heap;

    heap.push({50.0, 5});
    heap.push({50.0, 2});
    heap.push({50.0, 8});

    EXPECT_EQ(heap.pop().index, 2);
    EXPECT_EQ(heap.pop().index, 5);
    EXPECT_EQ(heap.pop().index, 8);
}

TEST(MaxHeapTest, BuildsHeapFromExistingItems) {
    MaxHeap heap({
        {10.0, 1},
        {40.0, 2},
        {20.0, 3},
        {30.0, 4}
    });

    EXPECT_EQ(heap.top().score, 40.0);
    EXPECT_EQ(heap.size(), 4);
}


// ---------------- COUNT MIN SKETCH TESTS ----------------

TEST(CountMinSketchTest, EstimatesInsertedFrequency) {
    CountMinSketch sketch(10000, 5);

    sketch.add("database_error", 10);
    sketch.add("payment_error", 5);

    EXPECT_EQ(sketch.estimate("database_error"), 10);
    EXPECT_EQ(sketch.estimate("payment_error"), 5);
}

TEST(CountMinSketchTest, AccumulatesRepeatedInsertions) {
    CountMinSketch sketch(10000, 5);

    sketch.add("timeout", 3);
    sketch.add("timeout", 7);

    EXPECT_EQ(sketch.estimate("timeout"), 10);
}

TEST(CountMinSketchTest, ReportsMemoryUsage) {
    CountMinSketch sketch(100, 5);

    EXPECT_EQ(sketch.memoryBytes(), 100 * 5 * sizeof(std::uint64_t));
}

TEST(CountMinSketchTest, RejectsZeroDimensions) {
    EXPECT_THROW(CountMinSketch(0, 5), std::invalid_argument);
    EXPECT_THROW(CountMinSketch(100, 0), std::invalid_argument);
}


// ---------------- SLIDING WINDOW TESTS ----------------

TEST(SlidingWindowTest, CountsEventsInsideWindow) {
    SlidingWindow window(1000);

    EXPECT_EQ(window.add(100), 1);
    EXPECT_EQ(window.add(500), 2);
    EXPECT_EQ(window.add(900), 3);
}

TEST(SlidingWindowTest, RemovesExpiredEvents) {
    SlidingWindow window(1000);

    window.add(100);
    window.add(500);

    // Event at 100 expires at timestamp 1100.
    EXPECT_EQ(window.add(1100), 2);
}

TEST(SlidingWindowTest, TracksPeakCount) {
    SlidingWindow window(1000);

    window.add(100);
    window.add(200);
    window.add(300);

    EXPECT_EQ(window.peak(), 3);

    window.add(1500);

    // Current count decreases, but historical peak remains.
    EXPECT_EQ(window.peak(), 3);
}

TEST(SlidingWindowTest, HandlesLateTimestamps) {
    SlidingWindow window(1000);

    window.add(1000);

    // Late timestamp is treated as the latest timestamp.
    EXPECT_EQ(window.add(900), 2);
}

TEST(SlidingWindowTest, RejectsNonPositiveWindow) {
    EXPECT_THROW(SlidingWindow(0), std::invalid_argument);
    EXPECT_THROW(SlidingWindow(-100), std::invalid_argument);
}

}  // namespace wb

