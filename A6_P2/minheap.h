#ifndef MINHEAP_H
#define MINHEAP_H

// Array-based binary MIN heap used as the priority queue for
// Dijkstra (Task 1) and Prim (Task 3).
// Each item has a key (distance / edge weight) and two vertex indices.
// Also used by Kruskal (Task 2) to take the edges cheapest-first.
// Ties on key are broken by 'from', then 'v', so the output never changes.
struct heapItem
{
    int key;   // priority: smaller comes out first
    int v;     // vertex reached
    int from;  // vertex we came from (used by Prim to print the edge)
};

class MinHeap
{
    private:
        heapItem* arr;
        int capacity;
        int count;

        bool lessThan(int a, int b); // compares arr[a] and arr[b] (key, then from, then v)
        void heapifyUp(int i);
        void heapifyDown(int i);
        void grow();

    public:
        MinHeap(int cap);
        ~MinHeap();

        void push(int key, int v, int from); // O(log n)
        heapItem pop();                      // removes and returns the min, O(log n)
        bool isEmpty();
};

#endif
