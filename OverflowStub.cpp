#include "Insert.h"

#include <algorithm>
#include <vector>

using namespace std;

namespace {

// Read the non-empty pairs in their stored order.
static vector<pair<int, int> > pairsOf(const Node& node) {
    vector<pair<int, int> > pairs;
    for (int i = 0; i < MAX_KEYS; ++i) {
        int key = getKey(node, i);
        if (key == EMPTY) break;
        pairs.push_back(make_pair(key, getValue(node, i)));
    }
    return pairs;
}

static Node makeNode(int type, const vector<pair<int, int> >& pairs,
                     size_t first, size_t last) {
    Node node = blankNode();
    node.values[0] = type;
    int slot = 0;
    for (size_t i = first; i < last; ++i, ++slot)
        setPair(node, slot, pairs[i].first, pairs[i].second);
    return node;
}

// Count free nodes without changing the free list. This lets us reject an
// insertion before writing anything if the complete split cascade cannot fit.
static int countFreeNodes(fstream& file) {
    Node head;
    if (!readNode(file, 0, head)) return -1;
    int current = head.values[1];
    int total = totalNodes(file);
    int count = 0;
    while (current != EMPTY) {
        if (current <= 0 || current >= total || count >= total) return -1;
        Node freeNode;
        if (!readNode(file, current, freeNode)) return -1;
        current = freeNode.values[1];
        ++count;
    }
    return count;
}

static bool writePairs(fstream& file, int index, int type,
                       const vector<pair<int, int> >& pairs,
                       size_t first, size_t last) {
    Node node = makeNode(type, pairs, first, last);
    return writeNode(file, index, node);
}

} // namespace

int handleLeafOverflow(fstream& file, const vector<int>& path,
                       int key, int byteOffset) {
    if (path.empty() || key == EMPTY || byteOffset < 0) return -1;

    // Build the leaf's six sorted entries in memory.
    const int leafIndex = path.back();
    Node leaf;
    if (!readNode(file, leafIndex, leaf) || !isLeaf(leaf)) return -1;

    vector<pair<int, int> > entries = pairsOf(leaf);
    if (entries.size() != MAX_KEYS) return -1;

    vector<pair<int, int> >::iterator where =
        lower_bound(entries.begin(), entries.end(),
                    make_pair(key, -2147483647));
    if (where != entries.end() && where->first == key) return -1;
    entries.insert(where, make_pair(key, byteOffset));

    // Every split of a full node creates one right sibling. If the root
    // itself splits, two child nodes are needed because node 1 must remain
    // the root index.
    int required = 0;
    bool splittingRoot = (path.size() == 1);
    ++required; // right half of the leaf
    if (splittingRoot) ++required; // left half copied out of root
    else {
        // Each full ancestor may split in turn. The root needs two children
        // rather than one sibling when its overflow is finally handled.
        for (int level = static_cast<int>(path.size()) - 2; level >= 0; --level) {
            Node parent;
            if (!readNode(file, path[level], parent) ||
                parent.values[0] != NON_LEAF) return -1;
            if (countKeys(parent) < MAX_KEYS) break;
            ++required; // right internal sibling
            if (level == 0) ++required; // root's left half child
        }
    }
    int available = countFreeNodes(file);
    if (available < required) return -1;

    // Split the leaf into 3 + 3 entries.
    const size_t mid = entries.size() / 2;
    int rightIndex = getFreeNode(file);
    if (rightIndex == -1) return -1;

    if (splittingRoot) {
        int leftIndex = getFreeNode(file);
        if (leftIndex == -1) return -1;

        if (!writePairs(file, leftIndex, LEAF, entries, 0, mid) ||
            !writePairs(file, rightIndex, LEAF, entries, mid, entries.size()))
            return -1;

        vector<pair<int, int> > rootPairs;
        rootPairs.push_back(make_pair(entries[mid - 1].first, leftIndex));
        rootPairs.push_back(make_pair(entries.back().first, rightIndex));
        Node newRoot = makeNode(NON_LEAF, rootPairs, 0, rootPairs.size());
        return writeNode(file, ROOT_INDEX, newRoot)
            ? (key <= entries[mid - 1].first ? leftIndex : rightIndex) : -1;
    }

    if (!writePairs(file, leafIndex, LEAF, entries, 0, mid) ||
        !writePairs(file, rightIndex, LEAF, entries, mid, entries.size()))
        return -1;

    int leftMax = entries[mid - 1].first;
    int rightMax = entries.back().first;
    const int resultLeaf = (key <= leftMax) ? leafIndex : rightIndex;
    int leftChild = leafIndex;
    int rightChild = rightIndex;

    // Insert the new right sibling into its parent. If that parent is full,
    // split its six child/max-key pairs and propagate upward.
    for (int level = static_cast<int>(path.size()) - 2; level >= 0; --level) {
        int parentIndex = path[level];
        Node parent;
        if (!readNode(file, parentIndex, parent) ||
            parent.values[0] != NON_LEAF) return -1;

        vector<pair<int, int> > parentPairs = pairsOf(parent);
        bool foundLeft = false;
        for (size_t i = 0; i < parentPairs.size(); ++i) {
            if (parentPairs[i].second == leftChild) {
                parentPairs[i].first = leftMax;
                foundLeft = true;
                break;
            }
        }
        if (!foundLeft) return -1;

        vector<pair<int, int> >::iterator pos =
            lower_bound(parentPairs.begin(), parentPairs.end(),
                        make_pair(rightMax, -2147483647));
        parentPairs.insert(pos, make_pair(rightMax, rightChild));

        if (parentPairs.size() <= MAX_KEYS) {
            Node updated = makeNode(NON_LEAF, parentPairs, 0, parentPairs.size());
            if (!writeNode(file, parentIndex, updated)) return -1;
            return resultLeaf;
        }

        // Parent overflow: split 6 entries into two internal nodes.
        const size_t parentMid = parentPairs.size() / 2;
        int newRightInternal = getFreeNode(file);
        if (newRightInternal == -1) return -1;

        if (parentIndex == ROOT_INDEX) {
            int newLeftInternal = getFreeNode(file);
            if (newLeftInternal == -1) return -1;

            if (!writePairs(file, newLeftInternal, NON_LEAF,
                            parentPairs, 0, parentMid) ||
                !writePairs(file, newRightInternal, NON_LEAF,
                            parentPairs, parentMid, parentPairs.size()))
                return -1;

            vector<pair<int, int> > rootPairs;
            rootPairs.push_back(make_pair(parentPairs[parentMid - 1].first,
                                          newLeftInternal));
            rootPairs.push_back(make_pair(parentPairs.back().first,
                                          newRightInternal));
            Node newRoot = makeNode(NON_LEAF, rootPairs, 0, rootPairs.size());
            if (!writeNode(file, ROOT_INDEX, newRoot)) return -1;

            // The inserted record is in the original leaf, whose index
            // remains unchanged for a non-root leaf split.
            return resultLeaf;
        }

        if (!writePairs(file, parentIndex, NON_LEAF,
                        parentPairs, 0, parentMid) ||
            !writePairs(file, newRightInternal, NON_LEAF,
                        parentPairs, parentMid, parentPairs.size()))
            return -1;

        leftChild = parentIndex;
        rightChild = newRightInternal;
        leftMax = parentPairs[parentMid - 1].first;
        rightMax = parentPairs.back().first;
    }

    return -1;
}
