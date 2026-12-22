#include "Insert.h"
using namespace std;

// Follow the child pointers from the root to the leaf that should hold 'key'.
// The indices of the visited nodes are stored in 'path'.
static bool findLeafPath(fstream& file, int key, vector<int>& path) {
    int numberOfNodes = totalNodes(file);
    int current = ROOT_INDEX;

    // A valid path can never be longer than the file (stops on cycles)
    while (static_cast<int>(path.size()) < numberOfNodes) {
        Node node;
        // Node 0 is the free list head, never part of the tree
        if (current <= 0 || !readNode(file, current, node)) {
            return false;
        }
        path.push_back(current);

        if (isLeaf(node)) {
            return true;
        }

        int count = countKeys(node);
        if (node.values[0] != NON_LEAF || count == 0) {
            return false;
        }

        // First child whose largest key is >= key.
        // A key larger than all of them goes into the last child.
        int i = 0;
        while (i < count - 1 && key > getKey(node, i)) {
            i++;
        }
        current = getValue(node, i);
    }
    return false;
}

// Insert the pair into a leaf that has free space, keeping the keys sorted
static void insertIntoLeaf(Node& leaf, int key, int byteOffset) {
    int i = countKeys(leaf);

    // Shift larger pairs one place to the right
    while (i > 0 && getKey(leaf, i - 1) > key) {
        setPair(leaf, i, getKey(leaf, i - 1), getValue(leaf, i - 1));
        i--;
    }
    setPair(leaf, i, key, byteOffset);
}

bool raiseSeparators(fstream& file, const vector<int>& path, int key) {
    // Every node on the path except the leaf
    for (size_t level = 0; level + 1 < path.size(); level++) {
        Node node;
        if (!readNode(file, path[level], node)) {
            return false;
        }

        // Only a key larger than the last separator changes anything
        int last = countKeys(node) - 1;
        if (last >= 0 && key > getKey(node, last)) {
            setPair(node, last, key, getValue(node, last));
            if (!writeNode(file, path[level], node)) {
                return false;
            }
        }
    }
    return true;
}

int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset) {
    // -1 marks an empty slot and is also SearchARecord's "not found";
    // byte offsets in a binary data file cannot be negative.
    if (Key == EMPTY || ByteOffset < 0) {
        return -1;
    }

    // The fstream closes itself on every return
    fstream file;
    if (!openIndexFile(file, filename)) {
        return -1;
    }

    Node root;
    if (!readNode(file, ROOT_INDEX, root)) {
        return -1;
    }

    // Empty tree: take node 1 from the free list and make it a leaf
    if (root.values[0] == EMPTY) {
        Node head;
        if (!readNode(file, 0, head) || head.values[1] != ROOT_INDEX) {
            return -1;
        }
        if (getFreeNode(file) != ROOT_INDEX) {
            return -1;
        }

        Node leaf = blankNode();
        leaf.values[0] = LEAF;
        setPair(leaf, 0, Key, ByteOffset);
        return writeNode(file, ROOT_INDEX, leaf) ? ROOT_INDEX : -1;
    }

    vector<int> path;
    if (!findLeafPath(file, Key, path)) {
        return -1;
    }

    int leafIndex = path.back();
    Node leaf;
    if (!readNode(file, leafIndex, leaf)) {
        return -1;
    }

    // Duplicate keys are not inserted
    for (int i = 0; i < countKeys(leaf); i++) {
        if (getKey(leaf, i) == Key) {
            return -1;
        }
    }

    // Full leaf: redistribution or splitting (Persons 4 and 5)
    if (countKeys(leaf) == MAX_KEYS) {
        return handleLeafOverflow(file, path, Key, ByteOffset);
    }

    insertIntoLeaf(leaf, Key, ByteOffset);

    if (!raiseSeparators(file, path, Key) ||
        !writeNode(file, leafIndex, leaf)) {
        return -1;
    }
    return leafIndex;
}
