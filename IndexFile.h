#ifndef INDEXFILE_H
#define INDEXFILE_H
#include <fstream>
#include <string>

const int MAX_KEYS = 5;
const int NODE_SIZE = 11 * sizeof(int);

const int ROOT_INDEX = 1;

const int LEAF = 0;
const int NON_LEAF = 1;
const int EMPTY = -1;

// Each node contains 11 integers:
// values[0]       = node type
// values[1], [3], [5], [7], [9]  = keys
// values[2], [4], [6], [8], [10] = values/offsets
struct Node {
    int values[11];
};

// Required functions
void CreateIndexFileFile(std::string filename, int numberOfRecords);
void DisplayIndexFileContent(std::string filename);

// File handling
bool openIndexFile(std::fstream& file, const std::string& filename);
int totalNodes(std::fstream& file);

// Node handling
Node blankNode();
bool readNode(std::fstream& file, int index, Node& node);
bool writeNode(std::fstream& file, int index, const Node& node);

// Free node management
int getFreeNode(std::fstream& file);
bool releaseNode(std::fstream& file, int index);

// Helper functions
bool isLeaf(const Node& n);
int countKeys(const Node& n);
int getKey(const Node& n, int i);
int getValue(const Node& n, int i);
void setPair(Node& n, int i, int key, int value);

//Insert function
int InsertNewRecordAtIndex(std::string filename, int Key, int ByteOffset);

//Search function
int SearchARecord(std::string filename, int RecordID);

#endif
