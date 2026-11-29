/**
 * @file HashMap.h
 * @brief Hash table with separate chaining (our replacement for std::unordered_map).
 *
 * HOW IT WORKS
 *   An array of "buckets"; each bucket is the head of a singly linked list.
 *
 *     buckets_
 *     [0] -> (17, a) -> (33, b) -> null      two keys collided in bucket 0
 *     [1] -> null
 *     [2] -> (42, c) -> null
 *     [3] -> null
 *
 *   A key's bucket is  hash(key) & (bucketCount - 1).  bucketCount is always
 *   a power of two, so the bitwise AND is a cheap replacement for `%`.
 *   Keys that land in the same bucket are kept in that bucket's linked list.
 *
 *   The LOAD FACTOR is size / bucketCount. Before it would pass 0.75 we
 *   double the bucket array and relink every node into its new bucket
 *   ("rehash"), so the average list stays shorter than one node.
 *
 * HASH FUNCTIONS
 *   Because only the LOW bits pick the bucket, a hash must spread every input
 *   bit into the low bits. Hash<int> uses the MurmurHash3 finalizer for that.
 *   IdentityHash (hash(k) = k) is deliberately bad: keys that are multiples of
 *   a large power of two all share their low bits and pile into one bucket.
 *   The benchmark's "under attack" experiment uses it to show the O(n) worst
 *   case (and the tests prove the map is still CORRECT, just slow).
 *
 * WHERE THE PROJECT USES IT
 *   - Pathfinding bookkeeping: cameFrom (cell -> parent) and gScore
 *     (cell -> cheapest known cost). Memory grows with the cells actually
 *     explored, not with the size of the whole maze.
 *   - Game coins: cell -> coin value (only a few cells have coins).
 *   - Leaderboard: player name -> record (string keys).
 *
 * COMPLEXITY (n = entries)
 *   put / find / contains / remove ...... O(1) average, O(n) worst case
 *   rehash .............................. O(n), but only after the size doubles,
 *                                         so it is O(1) amortized per insert
 */
#ifndef HASH_MAP_H
#define HASH_MAP_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

#include "ds/DynamicArray.h"

/**
 * Mixes all 64 bits of `x` so that changing any input bit changes about half
 * of the output bits (MurmurHash3's "fmix64" finalizer).
 */
inline std::uint64_t mixBits(std::uint64_t x) {
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return x;
}

/** Default hash functions, one specialization per key type we use. */
template <typename K>
struct Hash;  // intentionally not defined: using an unsupported key type is a compile error

template <>
struct Hash<int> {
    std::size_t operator()(int key) const {
        return static_cast<std::size_t>(mixBits(static_cast<std::uint32_t>(key)));
    }
};

template <>
struct Hash<std::string> {
    /** FNV-1a over the bytes, then mixed so the low bits are well spread. */
    std::size_t operator()(const std::string& key) const {
        std::uint64_t h = 1469598103934665603ULL;  // FNV offset basis
        for (unsigned char ch : key) {
            h ^= ch;
            h *= 1099511628211ULL;  // FNV prime
        }
        return static_cast<std::size_t>(mixBits(h));
    }
};

/** A deliberately weak hash (returns the key unchanged). Used only to demonstrate collisions. */
struct IdentityHash {
    std::size_t operator()(int key) const {
        return static_cast<std::size_t>(static_cast<std::uint32_t>(key));
    }
};

template <typename K, typename V, typename Hasher = Hash<K>>
class HashMap {
public:
    /** Creates an empty map. `initialBuckets` is rounded up to a power of two (minimum 8). */
    explicit HashMap(std::size_t initialBuckets = 16)
        : buckets_(nullptr), bucketCount_(roundUpToPowerOfTwo(initialBuckets)), size_(0) {
        buckets_ = new Node*[bucketCount_]();  // () zero-initializes: every list starts empty
    }

    /** Deep copy: copies every node into a fresh bucket array of the same size. O(n). */
    HashMap(const HashMap& other)
        : buckets_(nullptr),
          bucketCount_(other.bucketCount_ == 0 ? 8 : other.bucketCount_),
          size_(0),
          hasher_(other.hasher_) {
        buckets_ = new Node*[bucketCount_]();
        // Same bucket count as `other`, so every node belongs in the same bucket index b.
        for (std::size_t b = 0; b < other.bucketCount_; ++b) {
            for (Node* n = other.buckets_[b]; n != nullptr; n = n->next) {
                buckets_[b] = new Node{n->key, n->value, buckets_[b]};
                ++size_;
            }
        }
    }

    HashMap(HashMap&& other) noexcept
        : buckets_(other.buckets_), bucketCount_(other.bucketCount_), size_(other.size_),
          hasher_(other.hasher_) {
        // Leave `other` empty but usable: it gets a new bucket array on its next put().
        other.buckets_ = nullptr;
        other.bucketCount_ = 0;
        other.size_ = 0;
    }

    /** Copy-and-swap assignment (safe for self-assignment). */
    HashMap& operator=(HashMap other) noexcept {
        swap(other);
        return *this;
    }

    ~HashMap() {
        freeNodes();
        delete[] buckets_;
    }

    void swap(HashMap& other) noexcept {
        std::swap(buckets_, other.buckets_);
        std::swap(bucketCount_, other.bucketCount_);
        std::swap(size_, other.size_);
        std::swap(hasher_, other.hasher_);
    }

    /**
     * Inserts `key` -> `value`, or overwrites the value if the key exists.
     * Returns true if the key was new. O(1) average.
     */
    bool put(const K& key, const V& value) {
        ensureBuckets();
        Node* existing = findNode(key);
        if (existing != nullptr) {
            existing->value = value;
            return false;
        }
        insertNew(key, value);
        return true;
    }

    /**
     * Inserts `key` -> `value` only if the key is absent, and returns true if
     * it inserted. One chain walk instead of contains() followed by put().
     * The searches use it as "mark this cell visited unless it already was".
     * O(1) average.
     */
    bool insertIfAbsent(const K& key, const V& value) {
        ensureBuckets();
        if (findNode(key) != nullptr) return false;
        insertNew(key, value);
        return true;
    }

    /** Pointer to the value stored for `key`, or nullptr if absent. O(1) average. */
    V* find(const K& key) {
        Node* n = findNode(key);
        return n != nullptr ? &n->value : nullptr;
    }
    const V* find(const K& key) const {
        const Node* n = findNode(key);
        return n != nullptr ? &n->value : nullptr;
    }

    bool contains(const K& key) const { return findNode(key) != nullptr; }

    /** The value for `key`, or `fallback` if the key is absent. */
    V getOr(const K& key, const V& fallback) const {
        const V* v = find(key);
        return v != nullptr ? *v : fallback;
    }

    /** Removes `key`. Returns false if it was not present. O(1) average. */
    bool remove(const K& key) {
        if (bucketCount_ == 0) return false;
        std::size_t index = bucketFor(key);
        Node* previous = nullptr;
        for (Node* current = buckets_[index]; current != nullptr; current = current->next) {
            if (current->key == key) {
                if (previous == nullptr) buckets_[index] = current->next;  // removing the head
                else previous->next = current->next;                       // unlink from the middle
                delete current;
                --size_;
                return true;
            }
            previous = current;
        }
        return false;
    }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    std::size_t bucketCount() const { return bucketCount_; }
    double loadFactor() const {
        return bucketCount_ == 0 ? 0.0 : static_cast<double>(size_) / static_cast<double>(bucketCount_);
    }

    /** Length of the longest chain. Used to show what collisions do. O(n + buckets). */
    std::size_t longestChain() const {
        std::size_t longest = 0;
        for (std::size_t b = 0; b < bucketCount_; ++b) {
            std::size_t length = 0;
            for (Node* n = buckets_[b]; n != nullptr; n = n->next) ++length;
            if (length > longest) longest = length;
        }
        return longest;
    }

    /** Removes every entry, keeping the bucket array. O(n + buckets). */
    void clear() { freeNodes(); }

    /** Calls fn(key, value) for every entry, in no particular order. */
    template <typename Fn>
    void forEach(Fn fn) const {
        for (std::size_t b = 0; b < bucketCount_; ++b) {
            for (const Node* n = buckets_[b]; n != nullptr; n = n->next) fn(n->key, n->value);
        }
    }

    /** All keys, in no particular order. O(n). */
    DynamicArray<K> keys() const {
        DynamicArray<K> result;
        result.reserve(size_);
        forEach([&result](const K& key, const V&) { result.push_back(key); });
        return result;
    }

private:
    struct Node {
        K key;
        V value;
        Node* next;
    };

    static constexpr double MAX_LOAD_FACTOR = 0.75;

    static std::size_t roundUpToPowerOfTwo(std::size_t n) {
        std::size_t p = 8;
        while (p < n) p *= 2;
        return p;
    }

    std::size_t bucketFor(const K& key) const { return hasher_(key) & (bucketCount_ - 1); }

    /** Walks one chain looking for `key`. O(chain length). */
    Node* findNode(const K& key) const {
        if (bucketCount_ == 0) return nullptr;
        for (Node* n = buckets_[bucketFor(key)]; n != nullptr; n = n->next) {
            if (n->key == key) return n;
        }
        return nullptr;
    }

    /**
     * Adds a node for a key known to be absent. Grows the table first if this
     * insert would push the load factor past 0.75. O(1) amortized.
     */
    void insertNew(const K& key, const V& value) {
        if (static_cast<double>(size_ + 1) > MAX_LOAD_FACTOR * static_cast<double>(bucketCount_)) {
            rehash(bucketCount_ * 2);
        }
        std::size_t index = bucketFor(key);
        buckets_[index] = new Node{key, value, buckets_[index]};  // new node becomes the chain's head
        ++size_;
    }

    /** A moved-from map has no bucket array; give it one before inserting again. */
    void ensureBuckets() {
        if (buckets_ == nullptr) {
            bucketCount_ = 8;
            buckets_ = new Node*[bucketCount_]();
        }
    }

    /**
     * Moves every node into a bucket array of `newCount` buckets.
     * Nodes are relinked, not copied, so no key or value is reallocated. O(n).
     */
    void rehash(std::size_t newCount) {
        Node** newBuckets = new Node*[newCount]();
        for (std::size_t b = 0; b < bucketCount_; ++b) {
            Node* n = buckets_[b];
            while (n != nullptr) {
                Node* next = n->next;
                std::size_t index = hasher_(n->key) & (newCount - 1);
                n->next = newBuckets[index];
                newBuckets[index] = n;
                n = next;
            }
        }
        delete[] buckets_;
        buckets_ = newBuckets;
        bucketCount_ = newCount;
    }

    void freeNodes() {
        for (std::size_t b = 0; b < bucketCount_; ++b) {
            Node* n = buckets_[b];
            while (n != nullptr) {
                Node* next = n->next;
                delete n;
                n = next;
            }
            buckets_[b] = nullptr;
        }
        size_ = 0;
    }

    Node** buckets_;           // array of chain heads
    std::size_t bucketCount_;  // always a power of two (0 only after being moved from)
    std::size_t size_;         // number of entries
    Hasher hasher_;
};

#endif  // HASH_MAP_H
