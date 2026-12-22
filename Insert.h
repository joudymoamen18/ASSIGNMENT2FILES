#ifndef INSERT_H
#define INSERT_H

#include "IndexFile.h"
#include <vector>

// Raise the separator keys on the path so that each one is still the
// largest key of its child after 'key' is added under it.
// path[0] is the root and path.back() is the leaf (the leaf is not changed).
bool raiseSeparators(std::fstream& file, const std::vector<int>& path, int key);

// Integration point for Person 4 (splitting) and Person 5 (redistribution).
// Called by InsertNewRecordAtIndex() when the target leaf is full.
//
// On entry:
//   - file is open for reading and writing (do not close it)
//   - path holds the visited node indices, root first, full leaf last
//   - key is not in the tree
//   - nothing has been written to the file for this insertion
//
// Must return the index of the node that now holds the key, or -1 if there
// is no place for it. When returning -1, leave the file unchanged.
int handleLeafOverflow(std::fstream& file, const std::vector<int>& path,
                       int key, int byteOffset);

#endif
