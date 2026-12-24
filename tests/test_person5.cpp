#include "../Insert.h"
#include <iostream>
#include <string>
#include <vector>

using namespace std;

static int passed = 0;
static int failed = 0;
static const string F = "Person5IntegrationTest.bin";

static void check(bool ok, const string& name) {
    cout << (ok ? "PASS  " : "FAIL  ") << name << endl;
    if (ok) {
        ++passed;
    } else {
        ++failed;
    }
}

static vector<int> row(vector<int> v) {
    v.resize(11, -1);
    return v;
}

static vector<vector<int> > table(int freeHead, vector<vector<int> > used) {
    vector<vector<int> > t(1, row({-1, freeHead}));
    for (size_t i = 0; i < used.size(); ++i) {
        t.push_back(row(used[i]));
    }
    while (t.size() < 10) {
        int idx = static_cast<int>(t.size());
        t.push_back(row({-1, idx < 9 ? idx + 1 : -1}));
    }
    return t;
}

static vector<vector<int> > dumpFile(const string& filename) {
    vector<vector<int> > rows;
    fstream file;
    if (!openIndexFile(file, filename)) return rows;
    int n = totalNodes(file);
    for (int i = 0; i < n; ++i) {
        Node node;
        if (!readNode(file, i, node)) break;
        rows.push_back(vector<int>(node.values, node.values + 11));
    }
    return rows;
}

static void loadTable(const string& filename, const vector<vector<int> >& t) {
    CreateIndexFileFile(filename, static_cast<int>(t.size()));
    fstream file;
    openIndexFile(file, filename);
    for (size_t i = 0; i < t.size(); ++i) {
        Node node;
        for (int j = 0; j < 11; ++j) node.values[j] = t[i][j];
        writeNode(file, static_cast<int>(i), node);
    }
}

static bool insertAndVerify(const string& filename, int key, int offset,
                            int expectedNode) {
    int actualNode = InsertNewRecordAtIndex(filename, key, offset);
    int actualOffset = SearchARecord(filename, key);
    return actualNode == expectedNode && actualOffset == offset;
}

// Check full PDF pages 1-9 end-to-end without resetting the file between pages.
// Note: PDF page 2 text says "Insert: 30, 96" while pages 3-9 tables show
// offset 196 for key 30; we use 196 so every table matches byte-for-byte.
static void testPdfPages1To9EndToEnd() {
    cout << "\n=== 1. End-to-End PDF Pages 1-9 Integration ===\n";
    CreateIndexFileFile(F, 10);

    // Page 1
    bool ok = insertAndVerify(F, 3, 12, 1) &&
              insertAndVerify(F, 7, 24, 1) &&
              insertAndVerify(F, 10, 48, 1) &&
              insertAndVerify(F, 24, 60, 1) &&
              insertAndVerify(F, 14, 72, 1);
    check(ok && dumpFile(F) == table(2, {
        {0, 3, 12, 7, 24, 10, 48, 14, 72, 24, 60}
    }), "PDF Page 1: initial 5 insertions into node 1");

    // Page 2: root leaf split
    ok = insertAndVerify(F, 19, 84, 3);
    check(ok && dumpFile(F) == table(4, {
        {1, 10, 2, 24, 3},
        {0, 3, 12, 7, 24, 10, 48},
        {0, 14, 72, 19, 84, 24, 60}
    }), "PDF Page 2: insert (19,84) splits root into nodes 2 and 3");

    // Page 3 top
    ok = insertAndVerify(F, 30, 196, 3) &&
         insertAndVerify(F, 15, 108, 3) &&
         insertAndVerify(F, 1, 120, 2) &&
         insertAndVerify(F, 5, 132, 2);
    check(ok && dumpFile(F) == table(4, {
        {1, 10, 2, 30, 3},
        {0, 1, 120, 3, 12, 5, 132, 7, 24, 10, 48},
        {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 196}
    }), "PDF Page 3 top: fill both leaves and raise separator 24 -> 30");

    // Page 3 bottom: leaf split
    ok = insertAndVerify(F, 2, 144, 2);
    check(ok && dumpFile(F) == table(5, {
        {1, 3, 2, 10, 4, 30, 3},
        {0, 1, 120, 2, 144, 3, 12},
        {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 196},
        {0, 5, 132, 7, 24, 10, 48}
    }), "PDF Page 3 bottom: insert (2,144) splits node 2 into 2 and 4");

    // Page 4 top
    ok = insertAndVerify(F, 8, 156, 4) &&
         insertAndVerify(F, 9, 168, 4);
    check(ok && dumpFile(F) == table(5, {
        {1, 3, 2, 10, 4, 30, 3},
        {0, 1, 120, 2, 144, 3, 12},
        {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 196},
        {0, 5, 132, 7, 24, 8, 156, 9, 168, 10, 48}
    }), "PDF Page 4 top: insert (8,156) and (9,168) fill node 4");

    // Page 5 top: redistribution on insert
    ok = insertAndVerify(F, 6, 180, 4);
    check(ok && dumpFile(F) == table(5, {
        {1, 5, 2, 10, 4, 30, 3},
        {0, 1, 120, 2, 144, 3, 12, 5, 132},
        {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 196},
        {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48}
    }), "PDF Page 5 top: insert (6,180) redistributes (5,132) to node 2");

    // Page 5 bottom
    ok = insertAndVerify(F, 4, 192, 2);
    check(ok && dumpFile(F) == table(5, {
        {1, 5, 2, 10, 4, 30, 3},
        {0, 1, 120, 2, 144, 3, 12, 4, 192, 5, 132},
        {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 196},
        {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48}
    }), "PDF Page 5 bottom: insert (4,192) fills node 2");

    // Page 6: leaf split
    ok = insertAndVerify(F, 11, 204, 3);
    check(ok && dumpFile(F) == table(6, {
        {1, 5, 2, 10, 4, 15, 3, 30, 5},
        {0, 1, 120, 2, 144, 3, 12, 4, 192, 5, 132},
        {0, 11, 204, 14, 72, 15, 108},
        {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48},
        {0, 19, 84, 24, 60, 30, 196}
    }), "PDF Page 6: insert (11,204) splits node 3 into 3 and 5");

    // Page 7
    ok = insertAndVerify(F, 12, 216, 3) &&
         insertAndVerify(F, 13, 228, 3) &&
         insertAndVerify(F, 17, 240, 5) &&
         insertAndVerify(F, 18, 252, 5);
    check(ok && dumpFile(F) == table(6, {
        {1, 5, 2, 10, 4, 15, 3, 30, 5},
        {0, 1, 120, 2, 144, 3, 12, 4, 192, 5, 132},
        {0, 11, 204, 12, 216, 13, 228, 14, 72, 15, 108},
        {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48},
        {0, 17, 240, 18, 252, 19, 84, 24, 60, 30, 196}
    }), "PDF Page 7: insert 12, 13, 17, 18");

    // Page 8: leaf split
    ok = insertAndVerify(F, 16, 264, 5);
    check(ok && dumpFile(F) == table(7, {
        {1, 5, 2, 10, 4, 15, 3, 18, 5, 30, 6},
        {0, 1, 120, 2, 144, 3, 12, 4, 192, 5, 132},
        {0, 11, 204, 12, 216, 13, 228, 14, 72, 15, 108},
        {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48},
        {0, 16, 264, 17, 240, 18, 252},
        {0, 19, 84, 24, 60, 30, 196}
    }), "PDF Page 8: insert (16,264) splits node 5 into 5 and 6");

    // Page 9: leaf split triggers internal root split
    ok = insertAndVerify(F, 0, 276, 2);
    check(ok && dumpFile(F) == table(-1, {
        {1, 10, 8, 30, 9},
        {0, 0, 276, 1, 120, 2, 144},
        {0, 11, 204, 12, 216, 13, 228, 14, 72, 15, 108},
        {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48},
        {0, 16, 264, 17, 240, 18, 252},
        {0, 19, 84, 24, 60, 30, 196},
        {0, 3, 12, 4, 192, 5, 132},
        {1, 2, 2, 5, 7, 10, 4},
        {1, 15, 3, 18, 5, 30, 6}
    }), "PDF Page 9: insert (0,276) splits node 2 and root into 3-level tree");

    // Verify all 22 records remain searchable after Page 9
    const int keys[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
                        11, 12, 13, 14, 15, 16, 17, 18, 19, 24, 30};
    const int offs[] = {276, 120, 144, 12, 192, 132, 180, 24, 156, 168, 48,
                        204, 216, 228, 72, 108, 264, 240, 252, 84, 60, 196};
    bool allFound = true;
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        if (SearchARecord(F, keys[i]) != offs[i]) allFound = false;
    }
    check(allFound, "SearchARecord finds all 22 records after Page 9");

    const int missing[] = {-1, 20, 21, 22, 23, 25, 29, 31};
    bool noneFound = true;
    for (size_t i = 0; i < sizeof(missing) / sizeof(missing[0]); ++i) {
        if (SearchARecord(F, missing[i]) != -1) noneFound = false;
    }
    check(noneFound, "SearchARecord returns -1 for missing keys after Page 9");

    // File has 0 free nodes left: splitting a full leaf (node 3 or 4) must fail cleanly
    vector<vector<int> > before = dumpFile(F);
    check(InsertNewRecordAtIndex(F, 100, 1000) == 6,
          "non-full leaf still accepts insert when free list is empty");
    check(SearchARecord(F, 100) == 1000,
          "new global max 100 searchable across 3 levels");

    // Node 4 is full and its siblings in Node 8 (node 7 has 3 keys!) CAN redistribute!
    // Wait: check that Node 3 (left of node 5 in node 9) is full; Node 5 has 3 keys so
    // inserting into Node 3 triggers redistribution with Node 5!
    // Instead, verify inserting into a completely full subtree fails cleanly:
    // Fill node 7 (currently 3,4,5) -> 3,4,5,3a,3b not possible with ints, so fill node 2 (0,1,2)
    check(InsertNewRecordAtIndex(F, -5, 10) == 2 &&
          InsertNewRecordAtIndex(F, -4, 20) == 2,
          "fill node 2 to 5 keys when free list is empty");
    // Now node 2 has 5 keys (-5,-4,0,1,2), node 7 has 3 keys (3,4,5):
    // inserting -3 into node 2 redistributes with right sibling node 7 using 0 free nodes!
    check(InsertNewRecordAtIndex(F, -3, 30) == 2 &&
          SearchARecord(F, -3) == 30 &&
          SearchARecord(F, 2) == 144,
          "right-sibling redistribution succeeds with 0 free nodes");
}

static void testRedistributionEdgeCases() {
    cout << "\n=== 2. Redistribution Edge Cases ===\n";

    // Case A: Inserted key itself moves to left sibling -> must return left sibling index
    loadTable(F, table(4, {
        {1, 3, 2, 10, 3},
        {0, 1, 10, 2, 20, 3, 30},
        {0, 6, 60, 7, 70, 8, 80, 9, 90, 10, 100}
    }));
    check(InsertNewRecordAtIndex(F, 5, 50) == 2,
          "left redistribution returns left sibling when new key is smallest");
    check(dumpFile(F) == table(4, {
        {1, 5, 2, 10, 3},
        {0, 1, 10, 2, 20, 3, 30, 5, 50},
        {0, 6, 60, 7, 70, 8, 80, 9, 90, 10, 100}
    }), "left redistribution tree state when new key moved");
    check(SearchARecord(F, 5) == 50 && SearchARecord(F, 6) == 60,
          "moved key and existing keys searchable");

    // Case B: Left redistribution on rightmost leaf of 3-level tree with new global max
    loadTable(F, {
        row({-1, -1}),
        row({1, 5, 2, 20, 3}),
        row({1, 2, 4, 5, 5}),
        row({1, 10, 6, 20, 7}),
        row({0, 1, 10, 2, 20}),
        row({0, 3, 30, 4, 40, 5, 50}),
        row({0, 8, 80, 9, 90, 10, 100}),
        row({0, 12, 120, 14, 140, 16, 160, 18, 180, 20, 200})
    });
    check(InsertNewRecordAtIndex(F, 25, 250) == 7,
          "rightmost leaf left-redistribution with new max succeeds");
    check(SearchARecord(F, 25) == 250 && SearchARecord(F, 12) == 120,
          "new global max 25 and moved key 12 searchable across 3 levels");
    vector<vector<int> > d = dumpFile(F);
    check(d[1] == row({1, 5, 2, 25, 3}) &&
          d[3] == row({1, 12, 6, 25, 7}),
          "both parent and root separators raised to 25 and 12");

    // Case C: Right sibling redistribution (no left sibling)
    loadTable(F, table(4, {
        {1, 10, 2, 30, 3},
        {0, 2, 20, 4, 40, 6, 60, 8, 80, 10, 100},
        {0, 20, 200, 25, 250, 30, 300}
    }));
    check(InsertNewRecordAtIndex(F, 5, 50) == 2,
          "right redistribution returns leaf index when new key stays");
    check(dumpFile(F) == table(4, {
        {1, 8, 2, 30, 3},
        {0, 2, 20, 4, 40, 5, 50, 6, 60, 8, 80},
        {0, 10, 100, 20, 200, 25, 250, 30, 300}
    }), "right redistribution shifts right sibling and updates separator 10 -> 8");
    check(SearchARecord(F, 5) == 50 && SearchARecord(F, 10) == 100 &&
          SearchARecord(F, 8) == 80,
          "all keys searchable after right redistribution");

    // Case D: Left sibling full -> falls back to right sibling
    loadTable(F, table(5, {
        {1, 5, 2, 15, 3, 30, 4},
        {0, 1, 10, 2, 20, 3, 30, 4, 40, 5, 50},
        {0, 7, 70, 9, 90, 11, 110, 13, 130, 15, 150},
        {0, 20, 200, 25, 250, 30, 300}
    }));
    check(InsertNewRecordAtIndex(F, 10, 100) == 3,
          "full left sibling falls back to right sibling redistribution");
    check(dumpFile(F) == table(5, {
        {1, 5, 2, 13, 3, 30, 4},
        {0, 1, 10, 2, 20, 3, 30, 4, 40, 5, 50},
        {0, 7, 70, 9, 90, 10, 100, 11, 110, 13, 130},
        {0, 15, 150, 20, 200, 25, 250, 30, 300}
    }), "middle leaf redistributes (15,150) to right sibling node 4");

    // Case E: Both left and right siblings have space -> left sibling preferred
    loadTable(F, table(5, {
        {1, 5, 2, 15, 3, 30, 4},
        {0, 1, 10, 3, 30, 5, 50},
        {0, 7, 70, 9, 90, 11, 110, 13, 130, 15, 150},
        {0, 20, 200, 25, 250, 30, 300}
    }));
    check(InsertNewRecordAtIndex(F, 10, 100) == 3 &&
          dumpFile(F)[2] == row({0, 1, 10, 3, 30, 5, 50, 7, 70}),
          "left sibling chosen before right sibling when both have space");

    // Case F: Duplicate key on full leaf with non-full sibling -> rejected, unchanged
    vector<vector<int> > before = dumpFile(F);
    check(InsertNewRecordAtIndex(F, 10, 999) == -1 && dumpFile(F) == before,
          "duplicate key on full leaf rejected without modifying file");
}

static void testSplitAndCapacityEdgeCases() {
    cout << "\n=== 3. Multi-level Split & Capacity Edge Cases ===\n";

    // Case A: 3-level tree where rightmost leaf splits (sibling full, parent not full)
    // Must still raise root separator so the new max key is searchable!
    CreateIndexFileFile(F, 12);
    loadTable(F, {
        row({-1, 8}),
        row({1, 5, 2, 20, 3}),
        row({1, 2, 4, 5, 5}),
        row({1, 10, 6, 20, 7}),
        row({0, 1, 10, 2, 20}),
        row({0, 3, 30, 4, 40, 5, 50}),
        row({0, 6, 60, 7, 70, 8, 80, 9, 90, 10, 100}),
        row({0, 12, 120, 14, 140, 16, 160, 18, 180, 20, 200}),
        row({-1, 9}),
        row({-1, 10}),
        row({-1, 11}),
        row({-1, -1})
    });
    check(InsertNewRecordAtIndex(F, 30, 300) == 8,
          "rightmost leaf split in 3-level tree allocates node 8");
    check(SearchARecord(F, 30) == 300,
          "new global max 30 searchable after non-full parent split");
    check(dumpFile(F)[1] == row({1, 5, 2, 30, 3}),
          "root separator raised to 30 when level-1 parent did not split");

    // Case B: Insufficient free nodes for root split (needs 2, only 1 available)
    CreateIndexFileFile(F, 3);
    for (int k = 1; k <= 5; ++k) {
        InsertNewRecordAtIndex(F, k, k * 10);
    }
    vector<vector<int> > before = dumpFile(F);
    check(InsertNewRecordAtIndex(F, 6, 60) == -1 && dumpFile(F) == before,
          "root split rejected when only 1 free node exists (needs 2)");

    // Case C: Insufficient free nodes for cascading leaf + root split (needs 3, only 2 available)
    loadTable(F, {
        row({-1, 7}),
        row({1, 5, 2, 10, 3, 15, 4, 20, 5, 25, 6}),
        row({0, 1, 10, 2, 20, 3, 30, 4, 40, 5, 50}),
        row({0, 6, 60, 7, 70, 8, 80, 9, 90, 10, 100}),
        row({0, 11, 110, 12, 120, 13, 130, 14, 140, 15, 150}),
        row({0, 16, 160, 17, 170, 18, 180, 19, 190, 20, 200}),
        row({0, 21, 210, 22, 220, 23, 230, 24, 240, 25, 250}),
        row({-1, 8}),
        row({-1, -1})
    });
    before = dumpFile(F);
    check(InsertNewRecordAtIndex(F, 0, 999) == -1 && dumpFile(F) == before,
          "cascading root split rejected when only 2 free nodes exist (needs 3)");

    // Smoke test DisplayIndexFileContent
    DisplayIndexFileContent(F);

    // Corrupted circular pointer in internal node must terminate and return -1
    loadTable(F, {
        row({-1, 3}),
        row({1, 50, 2}),
        row({1, 50, 1})
    });
    check(SearchARecord(F, 10) == -1,
          "SearchARecord exits cleanly on corrupted circular child pointer");
}

int main() {
    testPdfPages1To9EndToEnd();
    testRedistributionEdgeCases();
    testSplitAndCapacityEdgeCases();

    cout << "\n========== PERSON 5 SUMMARY ==========\n";
    cout << "Passed: " << passed << "  Failed: " << failed << endl;
    return failed == 0 ? 0 : 1;
}
