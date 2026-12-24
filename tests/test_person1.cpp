#include "../IndexFile.h"
#include <iostream>
#include <cassert>
using namespace std;

int main() {

    const string f = "index.bin";

    // TEST 1: Create a new index file
    cout << "== 1. Freshly created file (10 nodes) ==\n";

    CreateIndexFileFile(f, 10);

    DisplayIndexFileContent(f);

    fstream file;

    assert(openIndexFile(file, f));

    assert(totalNodes(file) == 10);

    cout << "File creation test passed.\n";


    // TEST 2: Allocate the first free node

    cout << "\n== 2. Allocate root (should be node 1) ==\n";

    int root = getFreeNode(file);

    assert(root == 1);

    // Create a leaf node
    Node leaf = blankNode();

    leaf.values[0] = LEAF;

    // Insert five key-value pairs
    setPair(leaf, 0, 3, 12);
    setPair(leaf, 1, 7, 24);
    setPair(leaf, 2, 10, 48);
    setPair(leaf, 3, 14, 72);
    setPair(leaf, 4, 24, 60);

    // Write the leaf node to the file
    assert(writeNode(file, root, leaf));

    // Check the node
    assert(countKeys(leaf) == 5);
    assert(isLeaf(leaf));

    cout << "Root allocation test passed.\n";

    DisplayIndexFileContent(f);

    // TEST 3: Allocate three more nodes

    cout << "\n== 3. Allocate 3 more nodes ==\n";

    int a = getFreeNode(file);
    int b = getFreeNode(file);
    int c = getFreeNode(file);

    assert(a == 2);
    assert(b == 3);
    assert(c == 4);

    cout << "Allocated nodes: "
         << a << ", " << b << ", " << c << endl;

    cout << "Multiple allocation test passed.\n";

    DisplayIndexFileContent(f);

    // TEST 4: Release a node and reuse it

    cout << "\n== 4. Release node 3 and allocate again ==\n";

    assert(releaseNode(file, 3));

    cout << "Node 3 released successfully.\n";

    DisplayIndexFileContent(f);

    int reused = getFreeNode(file);

    assert(reused == 3);

    cout << "Node reused: " << reused << endl;

    // The next free node should be node 5
    assert(getFreeNode(file) == 5);

    cout << "Node reuse test passed.\n";

    // TEST 5: Exhaust the free list

    cout << "\n== 5. Exhaust the free list ==\n";

    int idx;
    int last = 0;

    while ((idx = getFreeNode(file)) != -1) {
        last = idx;
        cout << "Allocated node: " << idx << endl;
    }

    // Node 9 should be the last available node
    assert(last == 9);

    // No free nodes should remain
    assert(getFreeNode(file) == -1);

    cout << "Free list exhaustion test passed.\n";

    DisplayIndexFileContent(f);

    // TEST 6: Check invalid release

    cout << "\n== 6. Test invalid node release ==\n";

    // Node 0 is reserved for metadata
    assert(!releaseNode(file, 0));

    // Negative node index is invalid
    assert(!releaseNode(file, -1));

    // Index 10 is outside the file
    assert(!releaseNode(file, 10));

    cout << "Invalid release test passed.\n";


    file.close();

    cout << "ALL PERSON 1 TESTS PASSED!\n";

    return 0;
}
