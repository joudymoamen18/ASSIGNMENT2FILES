#include "IndexFile.h"
#include <iostream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

using namespace std;

static void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

static void runPdfDemo() {
    const string demoFile = "demo_index.bin";
    CreateIndexFileFile(demoFile, 10);

    const vector<pair<int, int> > records = {
        {3, 12}, {7, 24}, {10, 48}, {24, 60}, {14, 72},
        {19, 84},
        {30, 196}, {15, 108}, {1, 120}, {5, 132},
        {2, 144},
        {8, 156}, {9, 168},
        {6, 180},
        {4, 192},
        {11, 204},
        {12, 216}, {13, 228}, {17, 240}, {18, 252},
        {16, 264},
        {0, 276}
    };

    for (size_t i = 0; i < records.size(); ++i) {
        int nodeIdx = InsertNewRecordAtIndex(demoFile, records[i].first,
                                             records[i].second);
        cout << "Insert (" << records[i].first << ", " << records[i].second
             << ") -> node " << nodeIdx << "\n";
    }

    DisplayIndexFileContent(demoFile);
    cout << "Search key 6  -> offset " << SearchARecord(demoFile, 6) << "\n";
    cout << "Search key 0  -> offset " << SearchARecord(demoFile, 0) << "\n";
    cout << "Search key 99 -> offset " << SearchARecord(demoFile, 99) << "\n";
}

int main() {
    string filename = "index.bin";
    int choice = -1;

    while (choice != 0) {
        cout << "\n=== Modified B-Tree Index Menu ===\n"
             << "Active file: " << filename << "\n"
             << "1. Create index file\n"
             << "2. Insert record (Key, ByteOffset)\n"
             << "3. Search record (RecordID)\n"
             << "4. Display index file content\n"
             << "5. Change active filename\n"
             << "6. Run PDF pages 1-9 demo (demo_index.bin)\n"
             << "0. Exit\n"
             << "Choice: ";

        if (!(cin >> choice)) {
            clearInput();
            choice = -1;
            continue;
        }

        if (choice == 1) {
            int n = 0;
            cout << "Number of nodes (>= 2): ";
            if (cin >> n) {
                CreateIndexFileFile(filename, n);
            } else {
                clearInput();
            }
        } else if (choice == 2) {
            int key = 0, offset = 0;
            cout << "Enter Key and ByteOffset: ";
            if (cin >> key >> offset) {
                int res = InsertNewRecordAtIndex(filename, key, offset);
                if (res == -1) {
                    cout << "Insertion failed (-1).\n";
                } else {
                    cout << "Inserted at node " << res << ".\n";
                }
            } else {
                clearInput();
            }
        } else if (choice == 3) {
            int key = 0;
            cout << "Enter RecordID to search: ";
            if (cin >> key) {
                int res = SearchARecord(filename, key);
                if (res == -1) {
                    cout << "Record not found (-1).\n";
                } else {
                    cout << "ByteOffset: " << res << "\n";
                }
            } else {
                clearInput();
            }
        } else if (choice == 4) {
            DisplayIndexFileContent(filename);
        } else if (choice == 5) {
            cout << "Enter filename: ";
            cin >> filename;
        } else if (choice == 6) {
            runPdfDemo();
        }
    }

    return 0;
}
