#include "heap.h"

// Menu commands (same as inst.txt):
// 1 x   insert x            2     delete root
// 3 x   delete x            4     peek
// 5 a b replace a with b    6     switch min/max
// 7     heap sort demo      8     print heap
// 9     buildH demo         0     exit
int main(int argc, char* argv[])
{
    HEAP h(50);
    istream* in = &cin;
    ifstream file;
    if (argc > 1)
    {
        file.open(argv[1]);
        if (!file) { cout << "Cannot open " << argv[1] << endl; return 1; }
        in = &file;
    }

    int cmd;
    while (*in >> cmd && cmd != 0)
    {
        int a, b;
        switch (cmd)
        {
            case 1: *in >> a; h.insertH(a); cout << "Inserted " << a << endl; break;
            case 2: h.deleteMax(); break;
            case 3: *in >> a; h.deleteH(a); break;
            case 4: cout << "Peek: " << h.peek() << endl; break;
            case 5: *in >> a >> b; h.replace(a, b); break;
            case 6: h.switchMinMax(); break;
            case 7:
            {
                int arr[] = {3, 0, 7, 1, 2, 6, 5, 28, 77, 48};
                int n = 10;
                HEAP s(n);
                cout << "Heap sort input:  ";
                for (int i = 0; i < n; i++) cout << arr[i] << " ";
                s.heapSort(arr, n);
                cout << "\nHeap sort output: ";
                for (int i = 0; i < n; i++) cout << arr[i] << " ";
                cout << endl;
                break;
            }
            case 8:
                cout << "---- heap (sideways, root on the left) ----" << endl;
                h.printHeap(0, 0);
                h.printArray();
                break;
            case 9:
            {
                int arr[] = {3, 0, 7, 1, 2, 6, 5};
                HEAP f(7);
                f.buildH(arr, 7);
                cout << "buildH (Floyd) of 3 0 7 1 2 6 5:" << endl;
                f.printArray();
                break;
            }
            default: cout << "Unknown command " << cmd << endl;
        }
    }
    cout << "Bye" << endl;
    return 0;
}
