Assignment 5 - Heaps

Aagat Adhikari
Course: CSC 300, Fall 2026

FILES
  heap.h          - HEAP class (array-based max heap) from the base code
  heap.cpp        - All heap functions, including Tasks 1-5
  mainH.cpp       - Menu-driven test program (reads commands from inst.txt)
  inst.txt        - Test commands
  screenshot.png  - Output showing every function working

HOW TO COMPILE AND RUN (VS Code terminal)
  g++ -std=c++11 -Wall heap.cpp mainH.cpp -o heap.exe
  heap.exe inst.txt          (PowerShell: .\heap.exe inst.txt)
  Or press Ctrl+Shift+B in VS Code (uses .vscode/tasks.json).
  Run heap.exe with no file to type commands yourself.

COMMANDS
  1 x insert | 2 delete root | 3 x delete x | 4 peek | 5 a b replace a with b
  6 switch min/max | 7 heap sort demo | 8 print heap | 9 buildH demo | 0 exit

WHAT WAS IMPLEMENTED
  Task 1 heapifyDown(): swaps the node with its bigger child until it is
         larger than both children. O(log n).
  Task 2 buildH(): Floyd's optimization - copies the array, then calls
         heapifyDown on every non-leaf from n/2-1 down to 0. O(n).
         3 0 7 1 2 6 5 -> 7 2 6 1 0 3 5
  Task 3 replace(): finds the old value, overwrites it, then bubbles up if
         the new value is bigger, or down if it is smaller.
  Task 4 heapSort(): builds a max heap, swaps the root to the end, shrinks
         the heap, and heapifies down. O(n log n), ascending order.
  Task 5 switchMinMax(): flips the heap type and rebuilds bottom-up with
         heapifyDownMin() (min heap) or heapifyDown() (max heap). O(n).

NOTES
  - Added an isMinHeap flag so insert/delete/replace still work after
    switching to a min heap, and printArray() for clearer output.
