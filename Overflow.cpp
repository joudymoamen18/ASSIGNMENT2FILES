#include "Insert.h"

#include <algorithm>
#include <vector>

using namespace std;

namespace {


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





static int tryRedistribute(fstream& file, const vector<int>& path,
                           int leafIndex,
                           const vector<pair<int, int> >& entries, int key) {
    if (path.size() < 2) return -1; 

    const int parentIndex = path[path.size() - 2];
    Node parent;
    if (!readNode(file, parentIndex, parent) || parent.values[0] != NON_LEAF)
        return -1;

    const int parentCount = countKeys(parent);
    int childPos = -1;
    for (int i = 0; i < parentCount; ++i) {
        if (getValue(parent, i) == leafIndex) {
            childPos = i;
            break;
        }
    }
    if (childPos == -1) return -1;

    
    if (childPos > 0) {
        const int leftSibIndex = getValue(parent, childPos - 1);
        Node leftSib;
        if (readNode(file, leftSibIndex, leftSib) && isLeaf(leftSib)) {
            const int leftCount = countKeys(leftSib);
            if (leftCount < MAX_KEYS) {
                const pair<int, int> moved = entries.front();
                setPair(leftSib, leftCount, moved.first, moved.second);

                Node updatedLeaf = makeNode(LEAF, entries, 1, entries.size());
                const int newLeafMax = entries.back().first;

                setPair(parent, childPos - 1, moved.first, leftSibIndex);
                setPair(parent, childPos, newLeafMax, leafIndex);

                if (!writeNode(file, leftSibIndex, leftSib) ||
                    !writeNode(file, leafIndex, updatedLeaf) ||
                    !writeNode(file, parentIndex, parent) ||
                    !raiseSeparators(file, path, newLeafMax)) {
                    return -1;
                }
                return (key == moved.first) ? leftSibIndex : leafIndex;
            }
        }
    }

    
    if (childPos + 1 < parentCount) {
        const int rightSibIndex = getValue(parent, childPos + 1);
        Node rightSib;
        if (readNode(file, rightSibIndex, rightSib)) {
            if (isLeaf(rightSib)) {
                const int rightCount = countKeys(rightSib);
                if (rightCount < MAX_KEYS) {
                    const pair<int, int> moved = entries.back();
                    for (int i = rightCount; i > 0; --i) {
                        setPair(rightSib, i, getKey(rightSib, i - 1),
                                getValue(rightSib, i - 1));
                    }
                    setPair(rightSib, 0, moved.first, moved.second);

                    Node updatedLeaf = makeNode(LEAF, entries, 0, MAX_KEYS);
                    const int newLeafMax = entries[MAX_KEYS - 1].first;
                    setPair(parent, childPos, newLeafMax, leafIndex);
                    if (rightCount == 0) {
                        setPair(parent, childPos + 1, moved.first, rightSibIndex);
                    }

                    if (!writeNode(file, rightSibIndex, rightSib) ||
                        !writeNode(file, leafIndex, updatedLeaf) ||
                        !writeNode(file, parentIndex, parent)) {
                        return -1;
                    }
                    return (key == moved.first) ? rightSibIndex : leafIndex;
                }
            }
        }
    }

    return -1;
}

} 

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
                    make_pair(key, -1));
    if (where != entries.end() && where->first == key) return -1;
    entries.insert(where, make_pair(key, byteOffset));

    
    int redistributedNode = tryRedistribute(file, path, leafIndex, entries, key);
    if (redistributedNode != -1) return redistributedNode;




    
    int required = 0;
    bool splittingRoot = (path.size() == 1);
    ++required; // right half of the leaf
    if (splittingRoot) ++required; // left half copied out of root
    else {
        

        for (int level = static_cast<int>(path.size()) - 2; level >= 0; --level) {
            Node parent;
            if (!readNode(file, path[level], parent) ||
                parent.values[0] != NON_LEAF) return -1;
            if (countKeys(parent) < MAX_KEYS) break;
            ++required; 
            if (level == 0) ++required; 
        }
    }
    int available = countFreeNodes(file);
    if (available < required) return -1;

    const size_t mid = entries.size() / 2;

    if (splittingRoot) {
        int leftIndex = getFreeNode(file);
        int rightIndex = getFreeNode(file);
        if (leftIndex == -1 || rightIndex == -1) return -1;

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

    int rightIndex = getFreeNode(file);
    if (rightIndex == -1) return -1;

    if (!writePairs(file, leafIndex, LEAF, entries, 0, mid) ||
        !writePairs(file, rightIndex, LEAF, entries, mid, entries.size()))
        return -1;

    int leftMax = entries[mid - 1].first;
    int rightMax = entries.back().first;
    const int resultLeaf = (key <= leftMax) ? leafIndex : rightIndex;
    int leftChild = leafIndex;
    int rightChild = rightIndex;


    
    for (int level = static_cast<int>(path.size()) - 2; level >= 0; --level) {
        int parentIndex = path[level];
        Node parent;
        if (!readNode(file, parentIndex, parent) ||
            parent.values[0] != NON_LEAF) return -1;

        vector<pair<int, int> > parentPairs = pairsOf(parent);
        bool foundLeft = false;
        size_t leftPos = 0;
        for (size_t i = 0; i < parentPairs.size(); ++i) {
            if (parentPairs[i].second == leftChild) {
                parentPairs[i].first = leftMax;
                leftPos = i;
                foundLeft = true;
                break;
            }
        }
        if (!foundLeft) return -1;

        parentPairs.insert(parentPairs.begin() + static_cast<ptrdiff_t>(leftPos + 1),
                           make_pair(rightMax, rightChild));

        if (parentPairs.size() <= MAX_KEYS) {
            Node updated = makeNode(NON_LEAF, parentPairs, 0, parentPairs.size());
            if (!writeNode(file, parentIndex, updated)) return -1;
            if (level > 0) {
                vector<int> ancestorPath(path.begin(), path.begin() + level + 1);
                if (!raiseSeparators(file, ancestorPath, parentPairs.back().first))
                    return -1;
            }
            return resultLeaf;
        }

      
        
        const size_t parentMid = parentPairs.size() / 2;

        if (parentIndex == ROOT_INDEX) {
            int newLeftInternal = getFreeNode(file);
            int newRightInternal = getFreeNode(file);
            if (newLeftInternal == -1 || newRightInternal == -1) return -1;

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


            
            return resultLeaf;
        }

        int newRightInternal = getFreeNode(file);
        if (newRightInternal == -1) return -1;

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
