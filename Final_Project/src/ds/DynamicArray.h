/**
 * @file DynamicArray.h
 * @brief A resizable array written from scratch (our replacement for std::vector).
 *
 * HOW IT WORKS
 *   Elements live in one contiguous block on the heap. `size_` slots are in use
 *   out of `capacity_` allocated slots. When push_back finds the block full, it
 *   allocates a block twice as large, moves every element over, and frees the
 *   old block.
 *
 *   Because the capacity doubles, n push_backs trigger only about log2(n)
 *   resizes and roughly 2n element moves in total. Spread over n operations,
 *   that is a constant amount of work each: push_back is O(1) *amortized*,
 *   even though one individual resize costs O(n).
 *
 * WHERE THE PROJECT USES IT
 *   - Graph adjacency lists (one DynamicArray<Edge> per vertex)
 *   - Backing storage for Stack and MinHeap
 *   - Paths, animation event logs, and per-cell grids (terrain, draw state)
 *
 * COMPLEXITY
 *   operator[], back, size .......... O(1)
 *   push_back ....................... O(1) amortized, O(n) worst case (resize)
 *   pop_back ........................ O(1)
 *   removeAt(i) ..................... O(n)  (shifts later elements left)
 *   copy ............................ O(n)
 */
#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <cstddef>
#include <stdexcept>
#include <utility>

template <typename T>
class DynamicArray {
public:
    /** Creates an empty array. Nothing is allocated until the first push_back. */
    DynamicArray() : data_(nullptr), size_(0), capacity_(0) {}

    /** Creates an array that already holds `count` copies of `fill`. O(count). */
    explicit DynamicArray(std::size_t count, const T& fill = T())
        : data_(nullptr), size_(0), capacity_(0) {
        if (count > 0) {
            data_ = new T[count];
            capacity_ = count;
            for (std::size_t i = 0; i < count; ++i) data_[i] = fill;
            size_ = count;
        }
    }

    /** Deep copy: the new array gets its own block. O(n). */
    DynamicArray(const DynamicArray& other) : data_(nullptr), size_(0), capacity_(0) {
        if (other.size_ > 0) {
            data_ = new T[other.size_];
            capacity_ = other.size_;
            for (std::size_t i = 0; i < other.size_; ++i) data_[i] = other.data_[i];
            size_ = other.size_;
        }
    }

    /** Move: takes over the other array's block and leaves it empty. O(1). */
    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    /**
     * Copy-and-swap assignment. The parameter is already a copy (or a moved-in
     * value), so swapping with it is safe even for `a = a;`, and the old block
     * is freed when `other` goes out of scope.
     */
    DynamicArray& operator=(DynamicArray other) noexcept {
        swap(other);
        return *this;
    }

    ~DynamicArray() { delete[] data_; }

    /** Exchanges contents with another array in O(1). */
    void swap(DynamicArray& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    /** Bounds-checked element access. Throws std::out_of_range. O(1). */
    T& operator[](std::size_t index) {
        checkIndex(index);
        return data_[index];
    }
    const T& operator[](std::size_t index) const {
        checkIndex(index);
        return data_[index];
    }

    /** Last element. Throws std::out_of_range if empty. O(1). */
    T& back() {
        if (size_ == 0) throw std::out_of_range("DynamicArray::back() on an empty array");
        return data_[size_ - 1];
    }
    const T& back() const {
        if (size_ == 0) throw std::out_of_range("DynamicArray::back() on an empty array");
        return data_[size_ - 1];
    }

    /**
     * Appends a copy of `value`. O(1) amortized.
     *
     * Subtle case: `value` may refer to an element of THIS array
     * (e.g. `a.push_back(a[0])`). If we grew first, that reference would point
     * into the freed block. So when a resize is needed we copy the value out
     * before reallocating.
     */
    void push_back(const T& value) {
        if (size_ == capacity_) {
            T copy(value);
            grow();
            data_[size_++] = std::move(copy);
        } else {
            data_[size_++] = value;
        }
    }

    /** Appends by moving `value` in (no copy for strings or nested arrays). */
    void push_back(T&& value) {
        if (size_ == capacity_) {
            T moved(std::move(value));
            grow();
            data_[size_++] = std::move(moved);
        } else {
            data_[size_++] = std::move(value);
        }
    }

    /** Removes the last element. Throws std::out_of_range if empty. O(1). */
    void pop_back() {
        if (size_ == 0) throw std::out_of_range("DynamicArray::pop_back() on an empty array");
        --size_;
        data_[size_] = T();  // release anything the removed element owned (e.g. a string's memory)
    }

    /** Removes the element at `index`, shifting later elements left. O(n). */
    void removeAt(std::size_t index) {
        checkIndex(index);
        for (std::size_t i = index; i + 1 < size_; ++i) data_[i] = std::move(data_[i + 1]);
        --size_;
        data_[size_] = T();
    }

    /** Removes every element but keeps the allocated capacity for reuse. O(n). */
    void clear() {
        for (std::size_t i = 0; i < size_; ++i) data_[i] = T();
        size_ = 0;
    }

    /** Makes sure at least `newCapacity` slots exist, so later pushes do not resize. */
    void reserve(std::size_t newCapacity) {
        if (newCapacity > capacity_) reallocate(newCapacity);
    }

    // Raw pointers as iterators, so `for (const Edge& e : list)` works.
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

private:
    void checkIndex(std::size_t index) const {
        if (index >= size_) throw std::out_of_range("DynamicArray index out of range");
    }

    /** Geometric growth: 0 -> 4 -> 8 -> 16 -> ... */
    void grow() { reallocate(capacity_ == 0 ? 4 : capacity_ * 2); }

    /** Allocates a new block, moves the elements into it, frees the old one. O(n). */
    void reallocate(std::size_t newCapacity) {
        T* newData = new T[newCapacity];
        for (std::size_t i = 0; i < size_; ++i) newData[i] = std::move(data_[i]);
        delete[] data_;
        data_ = newData;
        capacity_ = newCapacity;
    }

    T* data_;               // heap block holding the elements
    std::size_t size_;      // slots in use
    std::size_t capacity_;  // slots allocated
};

#endif  // DYNAMIC_ARRAY_H
