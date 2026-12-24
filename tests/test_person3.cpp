#include "../Insert.h"
#include <iostream>
#include <string>
#include <vector>
using namespace std;

static int passed = 0, failed = 0;
static const string F = "Person3Test.bin";

static void check(bool ok, const string& name) {
    cout << (ok ? "PASS  " : "FAIL  ") << name << endl;
    ok ? passed++ : failed++;
}

// Whole file as a list of rows
static vector<vector<int> > dump() {
    vector<vector<int> > rows;
    fstream file;
    if (!openIndexFile(file, F)) return rows;
    int n = totalNodes(file);
    for (int i = 0; i < n; i++) {
        Node node;
        if (!readNode(file, i, node)) break;
        rows.push_back(vector<int>(node.values, node.values + 11));
    }
    return rows;
}

// A row as printed in the PDF: the given integers, then -1 up to 11
static vector<int> row(vector<int> v) {
    v.resize(11, -1);
    return v;
}

// A 10-node table: the used rows, then the rest of the free list
static vector<vector<int> > table(int freeHead, vector<vector<int> > used) {
    vector<vector<int> > t(1, row({-1, freeHead}));
    for (size_t i = 0; i < used.size(); i++) t.push_back(row(used[i]));
    while (t.size() < 10) {
        int i = static_cast<int>(t.size());
        t.push_back(row({-1, i < 9 ? i + 1 : -1}));
    }
    return t;
}

// Put the file into a given state (used to start from a PDF table)
static void load(const vector<vector<int> >& t) {
    CreateIndexFileFile(F, static_cast<int>(t.size()));
    fstream file;
    openIndexFile(file, F);
    for (size_t i = 0; i < t.size(); i++) {
        Node node;
        for (int j = 0; j < 11; j++) node.values[j] = t[i][j];
        writeNode(file, static_cast<int>(i), node);
    }
}

// Insert and check the returned node index, then search for the record
static bool add(int key, int offset, int node) {
    return InsertNewRecordAtIndex(F, key, offset) == node &&
            SearchARecord(F, key) == offset;
}

static vector<int> rootLeaf() { return dump()[1]; }

int main() {
    CreateIndexFileFile(F, 10);
    check(add(10, 100, 1), "first record into empty tree returns node 1");
    check(dump() == table(2, {{0, 10, 100}}), "node 1 is a leaf, free head is 2");
    check(add(5, 50, 1), "key smaller than all");
    check(add(30, 300, 1), "key larger than all");
    check(add(20, 200, 1), "key between existing keys");
    check(rootLeaf() == row({0, 5, 50, 10, 100, 20, 200, 30, 300}),
          "sorted, offsets stay with their keys");

    vector<vector<int> > before = dump();
    check(InsertNewRecordAtIndex(F, 20, 999) == -1 && dump() == before,
          "duplicate returns -1, file unchanged");
    check(SearchARecord(F, 20) == 200, "duplicate keeps original offset");
    check(InsertNewRecordAtIndex(F, -1, 5) == -1 &&
          InsertNewRecordAtIndex(F, 5, -1) == -1 && dump() == before,
          "reserved value -1 rejected");

    // PDF page 1: random order, exact expected file
    CreateIndexFileFile(F, 10);
    bool ok = add(3, 12, 1) && add(7, 24, 1) && add(10, 48, 1) &&
              add(24, 60, 1) && add(14, 72, 1);
    check(ok && dump() == table(2, {{0, 3, 12, 7, 24, 10, 48, 14, 72, 24, 60}}),
          "PDF page 1 table");

    // PDF page 1 -> page 2: full root leaf splits into nodes 2 and 3
    check(add(19, 84, 3) && dump() == table(4, {{1, 10, 2, 24, 3},
                                                {0, 3, 12, 7, 24, 10, 48},
                                                {0, 14, 72, 19, 84, 24, 60}}),
          "full root leaf splits into PDF page 2 table");
    check(add(99, 1, 3) && dump()[1] == row({1, 10, 2, 99, 3}),
          "new maximum after split raises root separator");

    // PDF page 2 -> page 3 (offset 196 is what the table shows for key 30)
    load(table(4, {{1, 10, 2, 24, 3}, {0, 3, 12, 7, 24, 10, 48},
                   {0, 14, 72, 19, 84, 24, 60}}));
    ok = add(30, 196, 3) && add(15, 108, 3) && add(1, 120, 2) && add(5, 132, 2);
    check(ok && dump() == table(4, {{1, 10, 2, 30, 3},
              {0, 1, 120, 3, 12, 5, 132, 7, 24, 10, 48},
              {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 196}}),
          "PDF page 3 table (root separator 24 -> 30)");

    // PDF page 3 bottom -> page 4
    load(table(5, {{1, 3, 2, 10, 4, 30, 3}, {0, 1, 120, 2, 144, 3, 12},
                   {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 196},
                   {0, 5, 132, 7, 24, 10, 48}}));
    ok = add(8, 156, 4) && add(9, 168, 4);
    check(ok && dump() == table(5, {{1, 3, 2, 10, 4, 30, 3},
              {0, 1, 120, 2, 144, 3, 12},
              {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 196},
              {0, 5, 132, 7, 24, 8, 156, 9, 168, 10, 48}}),
          "PDF page 4 table");

    // PDF page 5: insert 4 after the redistribution
    load(table(5, {{1, 5, 2, 10, 4, 30, 3}, {0, 1, 120, 2, 144, 3, 12, 5, 132},
                   {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 196},
                   {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48}}));
    ok = add(4, 192, 2);
    check(ok && dump() == table(5, {{1, 5, 2, 10, 4, 30, 3},
              {0, 1, 120, 2, 144, 3, 12, 4, 192, 5, 132},
              {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 196},
              {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48}}),
          "PDF page 5 table");

    // PDF page 6 -> page 7
    load(table(6, {{1, 5, 2, 10, 4, 15, 3, 30, 5},
                   {0, 1, 120, 2, 144, 3, 12, 4, 192, 5, 132},
                   {0, 11, 204, 14, 72, 15, 108},
                   {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48},
                   {0, 19, 84, 24, 60, 30, 196}}));
    ok = add(12, 216, 3) && add(13, 228, 3) && add(17, 240, 5) && add(18, 252, 5);
    check(ok && dump() == table(6, {{1, 5, 2, 10, 4, 15, 3, 30, 5},
              {0, 1, 120, 2, 144, 3, 12, 4, 192, 5, 132},
              {0, 11, 204, 12, 216, 13, 228, 14, 72, 15, 108},
              {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48},
              {0, 17, 240, 18, 252, 19, 84, 24, 60, 30, 196}}),
          "PDF page 7 table");

    // Two levels of internal nodes: every ancestor separator is raised
    load(table(5, {{1, 10, 2}, {1, 5, 3, 10, 4}, {0, 5, 50}, {0, 10, 100}}));
    ok = add(40, 400, 4);
    check(ok && dump() == table(5, {{1, 40, 2}, {1, 5, 3, 40, 4}, {0, 5, 50},
                                    {0, 10, 100, 40, 400}}),
          "new maximum raises separators on two levels");

    check(InsertNewRecordAtIndex("MissingFile.bin", 1, 1) == -1, "missing file");

    // Smallest legal file: one usable node
    CreateIndexFileFile(F, 2);
    check(add(1, 10, 1) && dump()[0] == row({-1, -1}), "2-node file");

    cout << "\nPassed: " << passed << "  Failed: " << failed << endl;
    return failed == 0 ? 0 : 1;
}
