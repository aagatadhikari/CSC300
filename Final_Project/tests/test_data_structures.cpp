/**
 * @file test_data_structures.cpp
 * @brief Normal and edge cases for DynamicArray, Stack, Queue, MinHeap, HashMap and Graph.
 */
#include <stdexcept>
#include <string>
#include <utility>

#include "TestFramework.h"
#include "core/Random.h"
#include "ds/DynamicArray.h"
#include "ds/Graph.h"
#include "ds/HashMap.h"
#include "ds/MinHeap.h"
#include "ds/Queue.h"
#include "ds/Stack.h"

// ===========================================================================
// DynamicArray
// ===========================================================================

TEST(dynamicArray_emptyArrayRejectsAccess) {
    DynamicArray<int> a;
    CHECK_EQ(a.size(), 0u);
    CHECK(a.empty());
    CHECK_EQ(a.capacity(), 0u);
    CHECK_THROWS(a[0], std::out_of_range);
    CHECK_THROWS(a.back(), std::out_of_range);
    CHECK_THROWS(a.pop_back(), std::out_of_range);
}

TEST(dynamicArray_pushBackAndIndex) {
    DynamicArray<int> a;
    for (int i = 0; i < 100; ++i) a.push_back(i * 3);
    CHECK_EQ(a.size(), 100u);
    CHECK_EQ(a.capacity(), 128u);  // 4 -> 8 -> 16 -> 32 -> 64 -> 128
    for (int i = 0; i < 100; ++i) CHECK_EQ(a[static_cast<std::size_t>(i)], i * 3);
    CHECK_EQ(a.back(), 297);
    CHECK_THROWS(a[100], std::out_of_range);
}

TEST(dynamicArray_growthIsGeometric) {
    // A million push_backs should cause only about 20 resizes (log2 of a million).
    DynamicArray<int> a;
    int resizes = 0;
    std::size_t lastCapacity = a.capacity();
    for (int i = 0; i < 1000000; ++i) {
        a.push_back(i);
        if (a.capacity() != lastCapacity) {
            ++resizes;
            lastCapacity = a.capacity();
        }
    }
    CHECK(resizes <= 20);
    CHECK_EQ(a[999999], 999999);
}

TEST(dynamicArray_popBackAndRemoveAt) {
    DynamicArray<std::string> a;
    a.push_back("a");
    a.push_back("b");
    a.push_back("c");
    a.push_back("d");
    a.removeAt(1);  // middle
    CHECK_EQ(a.size(), 3u);
    CHECK_EQ(a[0], std::string("a"));
    CHECK_EQ(a[1], std::string("c"));
    CHECK_EQ(a[2], std::string("d"));
    a.removeAt(0);  // front
    a.pop_back();   // back
    CHECK_EQ(a.size(), 1u);
    CHECK_EQ(a[0], std::string("c"));
    CHECK_THROWS(a.removeAt(5), std::out_of_range);
    a.pop_back();
    CHECK(a.empty());
}

TEST(dynamicArray_copyIsDeepAndMoveEmptiesSource) {
    DynamicArray<int> original;
    for (int i = 0; i < 10; ++i) original.push_back(i);
    DynamicArray<int> copy = original;
    copy[0] = 99;
    CHECK_EQ(original[0], 0);  // the copy has its own memory

    DynamicArray<int>& sameArray = copy;
    copy = sameArray;  // self-assignment must be harmless
    CHECK_EQ(copy.size(), 10u);
    CHECK_EQ(copy[0], 99);

    DynamicArray<int> moved = std::move(original);
    CHECK_EQ(moved.size(), 10u);
    CHECK_EQ(original.size(), 0u);
    original.push_back(7);  // a moved-from array is still usable
    CHECK_EQ(original[0], 7);
}

TEST(dynamicArray_pushBackOwnElementWhileGrowing) {
    // Edge case: the value being pushed lives inside the array that is about to reallocate.
    DynamicArray<std::string> a;
    a.push_back("first");
    while (a.size() < a.capacity()) a.push_back("filler");
    a.push_back(a[0]);  // triggers a resize while reading a[0]
    CHECK_EQ(a.back(), std::string("first"));
}

TEST(dynamicArray_fillConstructorAndClear) {
    DynamicArray<int> a(5, -1);
    CHECK_EQ(a.size(), 5u);
    for (int v : a) CHECK_EQ(v, -1);
    std::size_t capacity = a.capacity();
    a.clear();
    CHECK(a.empty());
    CHECK_EQ(a.capacity(), capacity);  // clear keeps the memory for reuse
}

// ===========================================================================
// Stack
// ===========================================================================

TEST(stack_lastInFirstOut) {
    Stack<int> s;
    s.push(1);
    s.push(2);
    s.push(3);
    CHECK_EQ(s.top(), 3);
    CHECK_EQ(s.peekAt(2), 1);  // bottom
    CHECK_EQ(s.pop(), 3);
    CHECK_EQ(s.pop(), 2);
    s.push(4);
    CHECK_EQ(s.pop(), 4);
    CHECK_EQ(s.pop(), 1);
    CHECK(s.empty());
}

TEST(stack_emptyStackThrows) {
    Stack<int> s;
    CHECK_THROWS(s.pop(), std::underflow_error);
    CHECK_THROWS(s.top(), std::underflow_error);
    CHECK_THROWS(s.peekAt(0), std::out_of_range);
    s.push(5);
    s.pop();
    CHECK_THROWS(s.pop(), std::underflow_error);  // empty again after use
}

TEST(stack_largeVolume) {
    Stack<int> s;
    for (int i = 0; i < 500000; ++i) s.push(i);
    CHECK_EQ(s.size(), 500000u);
    bool inOrder = true;
    for (int i = 499999; i >= 0; --i) {
        if (s.pop() != i) inOrder = false;
    }
    CHECK(inOrder);
    CHECK(s.empty());
}

// ===========================================================================
// Queue (circular buffer)
// ===========================================================================

TEST(queue_firstInFirstOut) {
    Queue<std::string> q;
    q.enqueue("a");
    q.enqueue("b");
    q.enqueue("c");
    CHECK_EQ(q.front(), std::string("a"));
    CHECK_EQ(q.dequeue(), std::string("a"));
    CHECK_EQ(q.dequeue(), std::string("b"));
    q.enqueue("d");
    CHECK_EQ(q.dequeue(), std::string("c"));
    CHECK_EQ(q.dequeue(), std::string("d"));
    CHECK(q.empty());
}

TEST(queue_wrapAroundThenGrow) {
    Queue<int> q;
    for (int i = 0; i < 6; ++i) q.enqueue(i);  // capacity 8: slots 0..5
    for (int i = 0; i < 4; ++i) CHECK_EQ(q.dequeue(), i);  // head moves to slot 4
    for (int i = 6; i < 12; ++i) q.enqueue(i);  // 6, 7 fill slots 6-7, then 8..11 wrap to slots 0-3
    CHECK_EQ(q.capacity(), 8u);  // exactly full, no growth yet
    CHECK_EQ(q.size(), 8u);
    CHECK_EQ(q.peekAt(4), 8);  // the first wrapped element
    q.enqueue(12);  // full while wrapped -> grows and unwraps
    CHECK_EQ(q.capacity(), 16u);
    for (int i = 4; i <= 12; ++i) CHECK_EQ(q.dequeue(), i);  // order survived the unwrap
    CHECK(q.empty());
}

TEST(queue_emptyQueueThrows) {
    Queue<int> q;
    CHECK_THROWS(q.dequeue(), std::underflow_error);
    CHECK_THROWS(q.front(), std::underflow_error);
    q.enqueue(1);
    q.dequeue();
    CHECK_THROWS(q.dequeue(), std::underflow_error);
}

TEST(queue_copyOfWrappedQueueKeepsOrder) {
    Queue<int> q;
    for (int i = 0; i < 8; ++i) q.enqueue(i);
    for (int i = 0; i < 5; ++i) q.dequeue();
    for (int i = 8; i < 12; ++i) q.enqueue(i);  // wrapped: 5 6 7 | 8 9 10 11
    Queue<int> copy = q;
    for (int i = 5; i < 12; ++i) CHECK_EQ(copy.dequeue(), i);
    CHECK_EQ(q.size(), 7u);  // the original is untouched
}

TEST(queue_interleavedLargeVolume) {
    // Many enqueue/dequeue cycles: the head wraps around the ring many times.
    Queue<int> q;
    int nextIn = 0;
    int nextOut = 0;
    bool inOrder = true;
    for (int round = 0; round < 10000; ++round) {
        for (int k = 0; k < 7; ++k) q.enqueue(nextIn++);
        for (int k = 0; k < 6; ++k) {
            if (q.dequeue() != nextOut++) inOrder = false;
        }
    }
    CHECK(inOrder);
    CHECK_EQ(q.size(), 10000u);
}

// ===========================================================================
// MinHeap
// ===========================================================================

TEST(minHeap_popsInAscendingOrder) {
    MinHeap<int> heap;
    Random rng(7);
    for (int i = 0; i < 10000; ++i) heap.push(rng.nextInt(1000) - 500);  // includes duplicates and negatives
    CHECK(heap.isValid());
    int previous = -1000000;
    bool ascending = true;
    int count = 0;
    while (!heap.empty()) {
        int value = heap.pop();
        if (value < previous) ascending = false;
        previous = value;
        ++count;
    }
    CHECK(ascending);
    CHECK_EQ(count, 10000);
}

TEST(minHeap_singleElementAndEmpty) {
    MinHeap<int> heap;
    CHECK_THROWS(heap.pop(), std::underflow_error);
    CHECK_THROWS(heap.top(), std::underflow_error);
    heap.push(42);
    CHECK_EQ(heap.top(), 42);
    CHECK_EQ(heap.pop(), 42);
    CHECK(heap.empty());
}

TEST(minHeap_validAfterEveryOperation) {
    MinHeap<int> heap;
    Random rng(99);
    bool alwaysValid = true;
    for (int i = 0; i < 2000; ++i) {
        if (rng.nextInt(3) == 0 && !heap.empty()) heap.pop();
        else heap.push(rng.nextInt(100));
        if (!heap.isValid()) alwaysValid = false;
    }
    CHECK(alwaysValid);
}

namespace {
struct Job {
    int priority;
    std::string name;
    bool operator<(const Job& other) const {
        if (priority != other.priority) return priority < other.priority;
        return name < other.name;
    }
};
}  // namespace

TEST(minHeap_customOrderingWithTieBreak) {
    MinHeap<Job> heap;
    heap.push(Job{2, "write"});
    heap.push(Job{1, "zeta"});
    heap.push(Job{1, "alpha"});
    heap.push(Job{3, "test"});
    CHECK_EQ(heap.pop().name, std::string("alpha"));  // same priority: name decides
    CHECK_EQ(heap.pop().name, std::string("zeta"));
    CHECK_EQ(heap.pop().name, std::string("write"));
    CHECK_EQ(heap.pop().name, std::string("test"));
}

// ===========================================================================
// HashMap
// ===========================================================================

TEST(hashMap_putFindUpdate) {
    HashMap<int, int> map;
    CHECK(map.put(5, 50));
    CHECK(map.put(7, 70));
    CHECK(!map.put(5, 55));  // existing key: value replaced, size unchanged
    CHECK_EQ(map.size(), 2u);
    CHECK_EQ(*map.find(5), 55);
    CHECK_EQ(map.getOr(7, -1), 70);
    CHECK(map.insertIfAbsent(9, 90));
    CHECK(!map.insertIfAbsent(9, 0));  // already there: not overwritten
    CHECK_EQ(*map.find(9), 90);
}

TEST(hashMap_missingKeysAndEmptyMap) {
    HashMap<int, int> map;
    CHECK(map.find(1) == nullptr);
    CHECK(!map.contains(1));
    CHECK_EQ(map.getOr(1, -1), -1);
    CHECK(!map.remove(1));
    CHECK_EQ(map.size(), 0u);
    CHECK_EQ(map.longestChain(), 0u);
}

TEST(hashMap_removeHeadMiddleAndTailOfAChain) {
    // IdentityHash + 8 buckets: keys 0, 8, 16, 24 all land in bucket 0 (one chain of 4).
    HashMap<int, int, IdentityHash> map(8);
    for (int k = 0; k < 4; ++k) map.put(k * 8, k);
    CHECK_EQ(map.longestChain(), 4u);
    CHECK(map.remove(8));   // middle
    CHECK(map.remove(24));  // head (newest node is at the head)
    CHECK(map.remove(0));   // tail
    CHECK(!map.remove(0));  // already gone
    CHECK_EQ(map.size(), 1u);
    CHECK_EQ(*map.find(16), 2);
}

TEST(hashMap_resizeKeepsEveryEntry) {
    HashMap<int, int> map;
    for (int i = 0; i < 100000; ++i) map.put(i * 7, i);
    CHECK_EQ(map.size(), 100000u);
    CHECK(map.loadFactor() <= 0.75);
    std::size_t buckets = map.bucketCount();
    CHECK((buckets & (buckets - 1)) == 0);  // still a power of two
    bool allFound = true;
    for (int i = 0; i < 100000; ++i) {
        const int* v = map.find(i * 7);
        if (v == nullptr || *v != i) allFound = false;
    }
    CHECK(allFound);
    CHECK(map.longestChain() < 12);  // a good hash keeps chains short
}

TEST(hashMap_negativeKeysAndRemovalAtScale) {
    HashMap<int, int> map;
    for (int i = -5000; i < 5000; ++i) map.put(i, -i);
    for (int i = -5000; i < 5000; i += 2) CHECK(map.remove(i));
    CHECK_EQ(map.size(), 5000u);
    CHECK(!map.contains(-5000));
    CHECK_EQ(*map.find(-4999), 4999);
}

TEST(hashMap_stringKeys) {
    HashMap<std::string, int> map;
    map.put("alice", 1);
    map.put("bob", 2);
    map.put("", 3);  // the empty string is a valid key
    map.put(std::string(1000, 'x'), 4);
    CHECK_EQ(*map.find("bob"), 2);
    CHECK_EQ(*map.find(""), 3);
    CHECK_EQ(*map.find(std::string(1000, 'x')), 4);
    CHECK(map.find("Alice") == nullptr);  // keys are case-sensitive
}

TEST(hashMap_adversarialKeysStayCorrectButCollide) {
    // Keys that are multiples of 65536 share all their low bits.
    HashMap<int, int, IdentityHash> weak;
    HashMap<int, int> strong;
    for (int i = 0; i < 3000; ++i) {
        weak.put(i << 16, i);
        strong.put(i << 16, i);
    }
    CHECK_EQ(weak.longestChain(), 3000u);  // every key in ONE bucket: O(n) lookups
    CHECK(strong.longestChain() < 10);     // the mixing hash spreads them out
    bool weakCorrect = true;
    for (int i = 0; i < 3000; ++i) {
        if (weak.getOr(i << 16, -1) != i) weakCorrect = false;
    }
    CHECK(weakCorrect);  // slow, but still correct
}

TEST(hashMap_copyIsDeepAndMovedFromMapIsReusable) {
    HashMap<std::string, int> a;
    a.put("x", 1);
    HashMap<std::string, int> b = a;
    b.put("x", 2);
    CHECK_EQ(*a.find("x"), 1);

    HashMap<std::string, int> c = std::move(a);
    CHECK_EQ(*c.find("x"), 1);
    CHECK(a.empty());
    CHECK(a.find("x") == nullptr);
    a.put("y", 5);  // moved-from map works again
    CHECK_EQ(*a.find("y"), 5);
    HashMap<std::string, int> d = a;  // and can be copied
    CHECK_EQ(d.size(), 1u);
}

// ===========================================================================
// Graph
// ===========================================================================

TEST(graph_edgesWeightsAndDegrees) {
    Graph g(4);
    g.addUndirectedEdge(0, 1, 1, 5);  // 0->1 costs 1, 1->0 costs 5
    g.addEdge(1, 2, 10);
    CHECK_EQ(g.vertexCount(), 4);
    CHECK_EQ(g.edgeCount(), 3u);
    CHECK(g.hasEdge(0, 1));
    CHECK(g.hasEdge(1, 0));
    CHECK(!g.hasEdge(2, 1));  // directed: only 1->2 exists
    CHECK_EQ(g.edgeWeight(0, 1), 1);
    CHECK_EQ(g.edgeWeight(1, 0), 5);
    CHECK_EQ(g.edgeWeight(0, 3), -1);
    CHECK_EQ(g.degree(1), 2);
    CHECK_EQ(g.degree(3), 0);  // isolated vertex
    CHECK(g.neighbors(3).empty());
    CHECK(g.setEdgeWeight(1, 2, 3));
    CHECK_EQ(g.edgeWeight(1, 2), 3);
    CHECK(!g.setEdgeWeight(2, 1, 3));
}

TEST(graph_rejectsInvalidInput) {
    Graph g(3);
    CHECK_THROWS(g.addEdge(-1, 0, 1), std::out_of_range);
    CHECK_THROWS(g.addEdge(0, 3, 1), std::out_of_range);
    CHECK_THROWS(g.addEdge(1, 1, 1), std::invalid_argument);   // self-loop
    CHECK_THROWS(g.addEdge(0, 1, -2), std::invalid_argument);  // negative weight breaks Dijkstra
    CHECK_THROWS(g.neighbors(7), std::out_of_range);
    CHECK_THROWS(Graph(-1), std::invalid_argument);
    CHECK_EQ(g.edgeCount(), 0u);  // nothing was added by the failed calls
}

TEST(graph_emptyGraph) {
    Graph g(0);
    CHECK_EQ(g.vertexCount(), 0);
    CHECK_EQ(g.edgeCount(), 0u);
    CHECK_THROWS(g.degree(0), std::out_of_range);
}
