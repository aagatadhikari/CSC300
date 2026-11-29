/**
 * @file MinHeap.h
 * @brief Binary min-heap, used as a priority queue.
 *
 * HOW IT WORKS
 *   A complete binary tree stored level by level in a DynamicArray:
 *
 *              [0] 2                    parent(i) = (i - 1) / 2
 *             /      \                  left(i)   = 2i + 1
 *         [1] 5      [2] 3              right(i)  = 2i + 2
 *         /   \      /
 *      [3] 9 [4] 6 [5] 4                array: [2, 5, 3, 9, 6, 4]
 *
 *   Heap property: every parent is <= its children (using T's operator<),
 *   so the minimum is always at index 0.
 *
 *   push: append at the end, then "sift up" — swap with the parent while
 *         smaller than it. At most one swap per level: O(log n).
 *   pop:  take index 0, move the last element into the root, then
 *         "sift down" — swap with the smaller child while larger than it.
 *         O(log n).
 *
 * WHERE THE PROJECT USES IT
 *   - Dijkstra, A* and Greedy best-first: always expand the cell with the
 *     lowest priority next (cost so far, cost + estimate, or estimate).
 *   - Leaderboard top-k: keep the k best scores seen so far; pushing a new
 *     score and popping the smallest keeps the heap at size k: O(n log k).
 *
 * WHY A HEAP AND NOT A SORTED ARRAY OR AN UNSORTED LIST
 *   Unsorted list: insert O(1) but find-min O(n) -> Dijkstra becomes O(V^2).
 *   Sorted array: find-min O(1) but insert O(n) (shifting).
 *   Heap: both O(log n), which is why Dijkstra runs in O((V + E) log V).
 *
 * COMPLEXITY
 *   push / pop ...... O(log n)        top / size / empty ...... O(1)
 */
#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include <cstddef>
#include <stdexcept>
#include <utility>

#include "ds/DynamicArray.h"

template <typename T>
class MinHeap {
public:
    /** Inserts `value`. O(log n). */
    void push(const T& value) {
        heap_.push_back(value);
        siftUp(heap_.size() - 1);
    }

    /** Removes and returns the smallest element. Throws std::underflow_error if empty. O(log n). */
    T pop() {
        if (heap_.empty()) throw std::underflow_error("MinHeap::pop() on an empty heap");
        T smallest = std::move(heap_[0]);
        if (heap_.size() > 1) heap_[0] = std::move(heap_.back());
        heap_.pop_back();
        if (!heap_.empty()) siftDown(0);
        return smallest;
    }

    /** The smallest element without removing it. Throws std::underflow_error if empty. O(1). */
    const T& top() const {
        if (heap_.empty()) throw std::underflow_error("MinHeap::top() on an empty heap");
        return heap_[0];
    }

    /** Element at array index `i` (level order). Read-only; used by trace mode. */
    const T& at(std::size_t i) const { return heap_[i]; }

    bool empty() const { return heap_.empty(); }
    std::size_t size() const { return heap_.size(); }
    void clear() { heap_.clear(); }

    /** True if every parent <= its children. Used by the unit tests. O(n). */
    bool isValid() const {
        for (std::size_t i = 1; i < heap_.size(); ++i) {
            if (heap_[i] < heap_[(i - 1) / 2]) return false;
        }
        return true;
    }

private:
    /** Moves the element at `i` up until its parent is not larger. */
    void siftUp(std::size_t i) {
        while (i > 0) {
            std::size_t parent = (i - 1) / 2;
            if (!(heap_[i] < heap_[parent])) break;
            swapSlots(i, parent);
            i = parent;
        }
    }

    /** Moves the element at `i` down until both children are not smaller. */
    void siftDown(std::size_t i) {
        const std::size_t n = heap_.size();
        while (true) {
            std::size_t smallest = i;
            std::size_t left = 2 * i + 1;
            std::size_t right = 2 * i + 2;
            if (left < n && heap_[left] < heap_[smallest]) smallest = left;
            if (right < n && heap_[right] < heap_[smallest]) smallest = right;
            if (smallest == i) return;
            swapSlots(i, smallest);
            i = smallest;
        }
    }

    void swapSlots(std::size_t a, std::size_t b) {
        T temp = std::move(heap_[a]);
        heap_[a] = std::move(heap_[b]);
        heap_[b] = std::move(temp);
    }

    DynamicArray<T> heap_;  // level-order storage of the complete binary tree
};

#endif  // MIN_HEAP_H
