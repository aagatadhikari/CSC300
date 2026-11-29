/**
 * @file Queue.h
 * @brief FIFO (first in, first out) queue implemented as a circular buffer.
 *
 * HOW IT WORKS
 *   Elements sit in a fixed block that we treat as a ring. `head_` is the
 *   index of the front element and `size_` is how many elements are stored.
 *
 *     capacity 8, head 6, size 4          logical order: a b c d
 *     index:  0   1   2   3   4   5   6   7
 *           [ c | d |   |   |   |   | a | b ]
 *                   ^ next enqueue   ^ head (next dequeue)
 *
 *   enqueue writes at (head + size) mod capacity, dequeue reads at head and
 *   moves head forward one slot, wrapping past the end back to index 0.
 *   Nothing is ever shifted, so both operations are O(1). When the ring is
 *   full it doubles, and the elements are copied out in logical order so the
 *   new ring starts again at index 0 ("unwrapping").
 *
 *   The capacity is always a power of two, so "mod capacity" is computed as
 *   "& (capacity - 1)", one bitwise AND. Our first version used %, and the
 *   benchmark showed the queue about 10x slower per operation than the stack:
 *   integer division costs tens of CPU cycles. The mask removed the gap.
 *
 * WHERE THE PROJECT USES IT
 *   Breadth-first search: cells are explored in the order they were
 *   discovered, which is exactly what makes BFS find the fewest-steps route.
 *
 * WHY NOT A DYNAMIC ARRAY THAT REMOVES FROM THE FRONT
 *   removeAt(0) shifts every remaining element: O(n) per dequeue, which
 *   would make BFS O(V^2). The ring buffer keeps dequeue O(1). A linked-list
 *   queue is also O(1) but allocates a node for every enqueue.
 *
 * COMPLEXITY
 *   enqueue ...... O(1) amortized      dequeue / front / size ...... O(1)
 */
#ifndef QUEUE_H
#define QUEUE_H

#include <cstddef>
#include <stdexcept>
#include <utility>

template <typename T>
class Queue {
public:
    Queue() : data_(nullptr), capacity_(0), head_(0), size_(0) {}

    /** Deep copy, stored unwrapped (front at index 0). O(n). */
    Queue(const Queue& other) : data_(nullptr), capacity_(0), head_(0), size_(0) {
        if (other.size_ > 0) {
            capacity_ = 8;
            while (capacity_ < other.size_) capacity_ *= 2;  // keep the capacity a power of two
            data_ = new T[capacity_];
            for (std::size_t i = 0; i < other.size_; ++i) data_[i] = other.data_[other.slot(i)];
            size_ = other.size_;
        }
    }

    Queue(Queue&& other) noexcept
        : data_(other.data_), capacity_(other.capacity_), head_(other.head_), size_(other.size_) {
        other.data_ = nullptr;
        other.capacity_ = 0;
        other.head_ = 0;
        other.size_ = 0;
    }

    /** Copy-and-swap assignment (safe for self-assignment). */
    Queue& operator=(Queue other) noexcept {
        swap(other);
        return *this;
    }

    ~Queue() { delete[] data_; }

    void swap(Queue& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(capacity_, other.capacity_);
        std::swap(head_, other.head_);
        std::swap(size_, other.size_);
    }

    /** Adds `value` at the back. O(1) amortized. */
    void enqueue(const T& value) {
        if (size_ == capacity_) {
            T copy(value);  // `value` might live inside this queue; copy it before growing
            grow();
            data_[slot(size_)] = std::move(copy);
        } else {
            data_[slot(size_)] = value;
        }
        ++size_;
    }

    /** Removes and returns the front element. Throws std::underflow_error if empty. O(1). */
    T dequeue() {
        if (size_ == 0) throw std::underflow_error("Queue::dequeue() on an empty queue");
        T value = std::move(data_[head_]);
        data_[head_] = T();
        head_ = (head_ + 1) & (capacity_ - 1);  // same as % capacity_, because capacity_ is a power of two
        --size_;
        return value;
    }

    /** The front element without removing it. Throws std::underflow_error if empty. */
    T& front() {
        if (size_ == 0) throw std::underflow_error("Queue::front() on an empty queue");
        return data_[head_];
    }
    const T& front() const {
        if (size_ == 0) throw std::underflow_error("Queue::front() on an empty queue");
        return data_[head_];
    }

    /** The element `position` places behind the front (0 = front). Used by trace mode. */
    const T& peekAt(std::size_t position) const {
        if (position >= size_) throw std::out_of_range("Queue::peekAt() past the back");
        return data_[slot(position)];
    }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }

    /** Removes every element, keeping the allocated ring. O(n). */
    void clear() {
        for (std::size_t i = 0; i < size_; ++i) data_[slot(i)] = T();
        head_ = 0;
        size_ = 0;
    }

private:
    /** Array index of the element `offset` places behind the front (wraps around the ring). */
    std::size_t slot(std::size_t offset) const { return (head_ + offset) & (capacity_ - 1); }

    /** Doubles the ring and unwraps it so the front lands at index 0. O(n). */
    void grow() {
        std::size_t newCapacity = (capacity_ == 0) ? 8 : capacity_ * 2;
        T* newData = new T[newCapacity];
        for (std::size_t i = 0; i < size_; ++i) newData[i] = std::move(data_[slot(i)]);
        delete[] data_;
        data_ = newData;
        capacity_ = newCapacity;
        head_ = 0;
    }

    T* data_;
    std::size_t capacity_;  // 0 or a power of two
    std::size_t head_;      // index of the front element
    std::size_t size_;  // number of stored elements
};

#endif  // QUEUE_H
