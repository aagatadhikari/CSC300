#include "minheap.h"

MinHeap::MinHeap(int cap)
{
    capacity = (cap > 0) ? cap : 1;
    count = 0;
    arr = new heapItem[capacity];
}

MinHeap::~MinHeap()
{
    delete[] arr;
}

// double the array when it is full
void MinHeap::grow()
{
    heapItem* bigger = new heapItem[capacity * 2];
    for (int i = 0; i < count; i++)
        bigger[i] = arr[i];
    delete[] arr;
    arr = bigger;
    capacity *= 2;
}

// true if item a should come out before item b
bool MinHeap::lessThan(int a, int b)
{
    if (arr[a].key != arr[b].key) return arr[a].key < arr[b].key;
    if (arr[a].from != arr[b].from) return arr[a].from < arr[b].from;
    return arr[a].v < arr[b].v;
}

// bubble up while smaller than the parent
void MinHeap::heapifyUp(int i)
{
    while (i > 0 && lessThan(i, (i - 1) / 2))
    {
        heapItem t = arr[i]; arr[i] = arr[(i - 1) / 2]; arr[(i - 1) / 2] = t;
        i = (i - 1) / 2;
    }
}

// bubble down, swapping with the smaller child
void MinHeap::heapifyDown(int i)
{
    while (true)
    {
        int s = i, l = 2 * i + 1, r = 2 * i + 2;
        if (l < count && lessThan(l, s)) s = l;
        if (r < count && lessThan(r, s)) s = r;
        if (s == i) return;
        heapItem t = arr[i]; arr[i] = arr[s]; arr[s] = t;
        i = s;
    }
}

void MinHeap::push(int key, int v, int from)
{
    if (count == capacity) grow();
    arr[count].key = key;
    arr[count].v = v;
    arr[count].from = from;
    heapifyUp(count);
    count++;
}

heapItem MinHeap::pop()
{
    heapItem top = arr[0];
    count--;
    arr[0] = arr[count];
    heapifyDown(0);
    return top;
}

bool MinHeap::isEmpty()
{
    return count == 0;
}
