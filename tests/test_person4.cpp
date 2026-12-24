#include "../Insert.h"
#include <cassert>
#include <iostream>
using namespace std;

int main() {
    const string f = "Person4SplitTest.bin";
    fstream file;
    Node node;

    // Case 1: a full root leaf splits into two leaves under a new root.
    CreateIndexFileFile(f, 20);
    for (int key = 1; key <= 5; ++key)
        assert(InsertNewRecordAtIndex(f, key, key * 10) == ROOT_INDEX);
    int inserted = InsertNewRecordAtIndex(f, 6, 60);
    assert(inserted > 0);
    assert(openIndexFile(file, f));
    assert(readNode(file, ROOT_INDEX, node));
    assert(node.values[0] == NON_LEAF && countKeys(node) == 2);
    file.close();
    for (int key = 1; key <= 6; ++key)
        assert(SearchARecord(f, key) == key * 10);
    cout << "PASS: root leaf split\n";

    // Case 2: splitting a leaf adds a sixth child to a full root. The root
    // itself must split, producing a new two-entry root over two internals.
    CreateIndexFileFile(f, 30);
    assert(openIndexFile(file, f));
    assert(getFreeNode(file) == ROOT_INDEX);
    Node root = blankNode();
    root.values[0] = NON_LEAF;
    for (int c = 0; c < 5; ++c) {
        int child = getFreeNode(file);
        assert(child == c + 2);
        Node leaf = blankNode();
        leaf.values[0] = LEAF;
        for (int j = 0; j < 5; ++j) {
            int key = c * 5 + j + 1;
            setPair(leaf, j, key, key * 10);
        }
        assert(writeNode(file, child, leaf));
        setPair(root, c, (c + 1) * 5, child);
    }
    assert(writeNode(file, ROOT_INDEX, root));
    file.close();

    inserted = InsertNewRecordAtIndex(f, 0, 999);
    assert(inserted > 0);
    assert(openIndexFile(file, f));
    assert(readNode(file, ROOT_INDEX, node));
    assert(node.values[0] == NON_LEAF && countKeys(node) == 2);
    file.close();
    assert(SearchARecord(f, 0) == 999);
    for (int key = 1; key <= 25; ++key)
        assert(SearchARecord(f, key) == key * 10);
    cout << "PASS: leaf split and full-root internal split\n";

    cout << "ALL PERSON 4 SPLIT TESTS PASSED!\n";
    return 0;
}
