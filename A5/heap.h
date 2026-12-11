#ifndef HEAP_H
#define HEAP_H

#include <iostream>
#include <fstream>
#include <string>
#include <sstream>

using namespace std;

class HEAP 
{
    private:
        int* array;
        int capacity;
        int heapSize;
        bool isMinHeap;   // false = max heap (default), true = min heap (after switchMinMax)

        int leftChild(int index);
        int rightChild(int index);
        int parent(int index);

        // These are for a Max Heap
        void heapifyUp(int index);
        void heapifyDown(int index); // Task 1

        // Helper function for a Min Heap - for task 5
        void heapifyDownMin(int index);

    public:
        HEAP(int size);
        ~HEAP();

        void buildH(int arr[], int n); // Task 2: Floyd's optimization
        void insertH(int data);
        void deleteMax();
        void deleteH(int data);
        int peek();

        void replace(int oldData, int newData); // Task 3
        void heapSort(int arr[], int n); // Task 4

        void printHeap(int index, int depth);
        void printArray();

        void switchMinMax();  // Task 5

};

#endif
