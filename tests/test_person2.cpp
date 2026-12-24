
#include "../IndexFile.h"
#include <iostream>
#include <fstream>
#include <string>

using namespace std;

int main()
{
    const string filename = "Person2Test.bin";

    int passed = 0;
    int failed = 0;

    // Create a fresh index file
    CreateIndexFileFile(filename, 10);

    fstream file;

    if (!openIndexFile(file, filename))
    {
        cout << "ERROR: Cannot open index file.\n";
        return 1;
    }

    // Helper: create an internal node
    Node internal = blankNode();
    internal.values[0] = NON_LEAF;

    // Node 1: Root
    setPair(internal, 0, 10, 8);
    setPair(internal, 1, 30, 9);

    if (!writeNode(file, 1, internal))
        return 1;

    // Node 8: Internal
    Node node8 = blankNode();
    node8.values[0] = NON_LEAF;

    setPair(node8, 0, 2, 2);
    setPair(node8, 1, 5, 7);
    setPair(node8, 2, 10, 4);

    if (!writeNode(file, 8, node8))
        return 1;

    // Node 9: Internal
    Node node9 = blankNode();
    node9.values[0] = NON_LEAF;

    setPair(node9, 0, 15, 3);
    setPair(node9, 1, 18, 5);
    setPair(node9, 2, 30, 6);

    if (!writeNode(file, 9, node9))
        return 1;

    // Node 2: Leaf
    Node node2 = blankNode();
    node2.values[0] = LEAF;

    setPair(node2, 0, 0, 276);
    setPair(node2, 1, 1, 120);
    setPair(node2, 2, 2, 144);

    if (!writeNode(file, 2, node2))
        return 1;

    // Node 7: Leaf
    Node node7 = blankNode();
    node7.values[0] = LEAF;

    setPair(node7, 0, 3, 12);
    setPair(node7, 1, 4, 192);
    setPair(node7, 2, 5, 132);

    if (!writeNode(file, 7, node7))
        return 1;

    // Node 4: Leaf
    Node node4 = blankNode();
    node4.values[0] = LEAF;

    setPair(node4, 0, 6, 180);
    setPair(node4, 1, 7, 24);
    setPair(node4, 2, 8, 156);
    setPair(node4, 3, 9, 168);
    setPair(node4, 4, 10, 48);

    if (!writeNode(file, 4, node4))
        return 1;

    // Node 3: Leaf
    Node node3 = blankNode();
    node3.values[0] = LEAF;

    setPair(node3, 0, 11, 204);
    setPair(node3, 1, 12, 216);
    setPair(node3, 2, 13, 228);
    setPair(node3, 3, 14, 72);
    setPair(node3, 4, 15, 108);

    if (!writeNode(file, 3, node3))
        return 1;

    // Node 5: Leaf
    Node node5 = blankNode();
    node5.values[0] = LEAF;

    setPair(node5, 0, 16, 264);
    setPair(node5, 1, 17, 240);
    setPair(node5, 2, 18, 252);

    if (!writeNode(file, 5, node5))
        return 1;

    // Node 6: Leaf
    Node node6 = blankNode();
    node6.values[0] = LEAF;

    setPair(node6, 0, 19, 84);
    setPair(node6, 1, 24, 60);
    setPair(node6, 2, 30, 196);

    if (!writeNode(file, 6, node6))
        return 1;

    file.close();

    // Test helper
    auto test = [&](int key, int expected)
        {
            int actual = SearchARecord(filename, key);

            cout << "Key: " << key
                << " | Expected: " << expected
                << " | Actual: " << actual;

            if (actual == expected)
            {
                cout << " | PASS\n";
                passed++;
            }
            else
            {
                cout << " | FAIL\n";
                failed++;
            }
        };

    cout << "\n========== EXISTING RECORDS ==========\n";

    // Exact records from Assignment page 9
    test(0, 276);
    test(1, 120);
    test(2, 144);
    test(3, 12);
    test(4, 192);
    test(5, 132);
    test(6, 180);
    test(7, 24);
    test(8, 156);
    test(9, 168);
    test(10, 48);
    test(11, 204);
    test(12, 216);
    test(13, 228);
    test(14, 72);
    test(15, 108);
    test(16, 264);
    test(17, 240);
    test(18, 252);
    test(19, 84);
    test(24, 60);
    test(30, 196);

    cout << "\n========== MISSING RECORDS ==========\n";

    test(-1, -1);
    test(20, -1);
    test(21, -1);
    test(22, -1);
    test(23, -1);
    test(25, -1);
    test(29, -1);
    test(31, -1);

    cout << "\n========== INVALID FILE ==========\n";

    int invalid = SearchARecord("MissingFile.bin", 5);

    cout << "Invalid file | Expected: -1"
        << " | Actual: " << invalid;

    if (invalid == -1)
    {
        cout << " | PASS\n";
        passed++;
    }
    else
    {
        cout << " | FAIL\n";
        failed++;
    }

    cout << "\n========== FINAL RESULT ==========\n";
    cout << "Passed: " << passed << endl;
    cout << "Failed: " << failed << endl;

    if (failed == 0)
        cout << "ALL SEARCH TESTS PASSED!\n";
    else
        cout << "SOME SEARCH TESTS FAILED!\n";

    return failed == 0 ? 0 : 1;
}
