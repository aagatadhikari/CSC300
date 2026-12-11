#include "heap.h"

// Constructor: allocate an empty heap with room for 'size' values
HEAP::HEAP(int size)
{
    capacity = size;
    heapSize = 0;
    isMinHeap = false;
    array = new int[capacity];
}

// Destructor: free the array
HEAP::~HEAP()
{
    delete[] array;
}

// Index helpers for a heap stored in an array
int HEAP::leftChild(int index)  { return 2 * index + 1; }
int HEAP::rightChild(int index) { return 2 * index + 2; }
int HEAP::parent(int index)     { return (index - 1) / 2; }

// Bubble a value up while it is "better" than its parent
// (bigger for a max heap, smaller for a min heap)
void HEAP::heapifyUp(int index)
{
    while (index > 0)
    {
        int p = parent(index);
        bool outOfOrder = isMinHeap ? (array[index] < array[p]) : (array[index] > array[p]);
        if (!outOfOrder)
            break;
        swap(array[index], array[p]);
        index = p;
    }
}

// Task 1: bubble the replacement node DOWN after a deletion (max heap).
// Swap with the bigger child until the node is bigger than both children.
void HEAP::heapifyDown(int index)
{
    while (true)
    {
        int largest = index;
        int l = leftChild(index);
        int r = rightChild(index);

        if (l < heapSize && array[l] > array[largest]) largest = l;
        if (r < heapSize && array[r] > array[largest]) largest = r;

        if (largest == index)   // heap property holds, stop
            break;

        swap(array[index], array[largest]);
        index = largest;        // keep going down from the child's spot
    }
}

// Task 5 helper: same as heapifyDown but for a MIN heap
// (swap with the smaller child).
void HEAP::heapifyDownMin(int index)
{
    while (true)
    {
        int smallest = index;
        int l = leftChild(index);
        int r = rightChild(index);

        if (l < heapSize && array[l] < array[smallest]) smallest = l;
        if (r < heapSize && array[r] < array[smallest]) smallest = r;

        if (smallest == index)
            break;

        swap(array[index], array[smallest]);
        index = smallest;
    }
}

// Task 2: build a max heap from an array using Floyd's optimization.
// Copy the values in, then heapifyDown every non-leaf node from the
// last one (n/2 - 1) back to the root. Runs in O(n).
void HEAP::buildH(int arr[], int n)
{
    if (n > capacity)
    {
        delete[] array;
        capacity = n;
        array = new int[capacity];
    }

    for (int i = 0; i < n; i++)
        array[i] = arr[i];
    heapSize = n;
    isMinHeap = false;

    for (int i = n / 2 - 1; i >= 0; i--)
        heapifyDown(i);
}

// Insert: add at the end, then bubble up
void HEAP::insertH(int data)
{
    if (heapSize == capacity)
    {
        cout << "Heap is full, cannot insert " << data << endl;
        return;
    }
    array[heapSize] = data;
    heapSize++;
    heapifyUp(heapSize - 1);
}

// Delete the root: move the last value to the root, then bubble it down
void HEAP::deleteMax()
{
    if (heapSize == 0)
    {
        cout << "Heap is empty" << endl;
        return;
    }
    cout << "Deleted root " << array[0] << endl;
    array[0] = array[heapSize - 1];
    heapSize--;
    if (isMinHeap) heapifyDownMin(0);
    else heapifyDown(0);
}

// Delete any value: replace it with the last value, then fix both directions
void HEAP::deleteH(int data)
{
    int i = 0;
    while (i < heapSize && array[i] != data)
        i++;
    if (i == heapSize)
    {
        cout << data << " not found" << endl;
        return;
    }

    array[i] = array[heapSize - 1];
    heapSize--;
    if (i < heapSize)
    {
        heapifyUp(i);
        if (isMinHeap) heapifyDownMin(i);
        else heapifyDown(i);
    }
    cout << "Deleted " << data << endl;
}

// Return the root (max, or min after switching); -1 if empty
int HEAP::peek()
{
    if (heapSize == 0)
    {
        cout << "Heap is empty" << endl;
        return -1;
    }
    return array[0];
}

// Task 3: replace oldData with newData.
// Find it (O(n)), overwrite it, then bubble up or down depending on
// whether the new value moved toward or away from the root.
void HEAP::replace(int oldData, int newData)
{
    int i = 0;
    while (i < heapSize && array[i] != oldData)
        i++;
    if (i == heapSize)
    {
        cout << oldData << " not found, nothing replaced" << endl;
        return;
    }

    array[i] = newData;
    bool moveUp = isMinHeap ? (newData < oldData) : (newData > oldData);
    if (moveUp)
        heapifyUp(i);
    else if (isMinHeap)
        heapifyDownMin(i);
    else
        heapifyDown(i);

    cout << "Replaced " << oldData << " with " << newData << endl;
}

// Task 4: heap sort (ascending) on arr[] using this heap.
// Build a max heap, then repeatedly swap the max to the end and
// shrink the heap by one. O(n log n). Result is copied back into arr[].
void HEAP::heapSort(int arr[], int n)
{
    buildH(arr, n);

    for (int end = n - 1; end > 0; end--)
    {
        swap(array[0], array[end]);  // max goes to its final spot
        heapSize--;                  // it is no longer part of the heap
        heapifyDown(0);
    }

    for (int i = 0; i < n; i++)
        arr[i] = array[i];

    heapSize = 0;   // the sorted array is not a heap anymore, so empty it
}

// Task 5: convert a max heap into a min heap and vice versa.
// Run Floyd's bottom-up build again with the other comparison.
void HEAP::switchMinMax()
{
    isMinHeap = !isMinHeap;
    for (int i = heapSize / 2 - 1; i >= 0; i--)
    {
        if (isMinHeap) heapifyDownMin(i);
        else heapifyDown(i);
    }
    cout << "Heap is now a " << (isMinHeap ? "MIN" : "MAX") << " heap" << endl;
}

// Print the heap sideways (right subtree on top), indented by depth
void HEAP::printHeap(int index, int depth)
{
    if (index >= heapSize)
        return;
    printHeap(rightChild(index), depth + 1);
    for (int i = 0; i < depth; i++)
        cout << "    ";
    cout << array[index] << endl;
    printHeap(leftChild(index), depth + 1);
}

// Print the heap as its array
void HEAP::printArray()
{
    cout << "Array: [";
    for (int i = 0; i < heapSize; i++)
        cout << array[i] << (i + 1 < heapSize ? ", " : "");
    cout << "]" << endl;
}
