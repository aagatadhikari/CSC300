/**
 * @file Stack.h
 * @brief LIFO (last in, first out) stack built on our DynamicArray.
 *
 * HOW IT WORKS
 *   The top of the stack is the END of the array. push = push_back and
 *   pop = pop_back, so no element is ever shifted.
 *
 *        push(7)            pop() -> 7
 *   [3, 5] ------> [3, 5, 7] ------> [3, 5]
 *                         ^ top
 *
 * WHERE THE PROJECT USES IT
 *   1. Maze generation: the iterative "recursive backtracker" keeps the
 *      current carving path on a stack and pops to backtrack at dead ends.
 *   2. Depth-first search: the frontier of cells still to explore.
 *   3. Path reconstruction: parent links run goal -> start, so we push them
 *      and pop to get start -> goal order.
 *   4. Game undo: every move is pushed; undo pops the most recent one.
 *   5. Leaderboard: reverses the min-heap's ascending output into rank order.
 *
 * WHY AN ARRAY AND NOT A LINKED LIST
 *   Both give O(1) push/pop. The array version needs no allocation per push
 *   (only an occasional doubling) and keeps elements next to each other in
 *   memory, which is faster in practice. A linked stack's one advantage, no
 *   resize spikes, does not matter for this program.
 *
 * COMPLEXITY
 *   push ...... O(1) amortized      pop / top / size / empty ...... O(1)
 */
#ifndef STACK_H
#define STACK_H

#include <cstddef>
#include <stdexcept>
#include <utility>

#include "ds/DynamicArray.h"

template <typename T>
class Stack {
public:
    /** Puts `value` on top. O(1) amortized. */
    void push(const T& value) { items_.push_back(value); }

    /** Removes and returns the top element. Throws std::underflow_error if empty. O(1). */
    T pop() {
        if (items_.empty()) throw std::underflow_error("Stack::pop() on an empty stack");
        T value = std::move(items_.back());
        items_.pop_back();
        return value;
    }

    /** The top element without removing it. Throws std::underflow_error if empty. O(1). */
    T& top() {
        if (items_.empty()) throw std::underflow_error("Stack::top() on an empty stack");
        return items_.back();
    }
    const T& top() const {
        if (items_.empty()) throw std::underflow_error("Stack::top() on an empty stack");
        return items_.back();
    }

    /**
     * The element `depth` places below the top (0 = top). Read-only; used by
     * trace mode to print the stack's contents. O(1).
     */
    const T& peekAt(std::size_t depth) const {
        if (depth >= items_.size()) throw std::out_of_range("Stack::peekAt() past the bottom");
        return items_[items_.size() - 1 - depth];
    }

    bool empty() const { return items_.empty(); }
    std::size_t size() const { return items_.size(); }
    void clear() { items_.clear(); }

private:
    DynamicArray<T> items_;  // items_[size-1] is the top
};

#endif  // STACK_H
