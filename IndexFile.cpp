#include "IndexFile.h"
#include <iostream>
using namespace std;

// Make a node where all values are initially -1
Node blankNode() {
    Node n;
    for (int i = 0; i < 11; i++) {
        n.values[i] = -1;
    }
    return n;
}

// Check if the node is a leaf
bool isLeaf(const Node& n) {
    return n.values[0] == LEAF;
}

// Get a key from the node
int getKey(const Node& n, int i) {
    if (i < 0 || i >= MAX_KEYS) {
        return -1;
    }
    return n.values[1 + 2 * i];
}

// Get the value/offset associated with a key
int getValue(const Node& n, int i) {
    if (i < 0 || i >= MAX_KEYS) {
        return -1;
    }
    return n.values[2 + 2 * i];
}

// Set a key and its associated value/offset
void setPair(Node& n, int i, int key, int value) {
    if (i < 0 || i >= MAX_KEYS) {
        return;
    }
    n.values[1 + 2 * i] = key;
    n.values[2 + 2 * i] = value;
}

// Count how many keys are stored in a node
int countKeys(const Node& n) {
    int count = 0;
    for (int i = 0; i < MAX_KEYS; i++) {
        if (getKey(n, i) != -1) {
            count++;
        }
    }
    return count;
}

// Open an existing binary index file
bool openIndexFile(fstream& file, const string& filename) {
    if (file.is_open()) {
        file.close();
    }
    file.clear();
    file.open(
        filename.c_str(),
        ios::in | ios::out | ios::binary
    );
    return file.is_open();
}

// Calculate the number of nodes in the file
int totalNodes(fstream& file) {
    file.clear();
    file.seekg(0, ios::end);
    if (file.fail()) {
        return -1;
    }
    streamoff fileSize = file.tellg();

    if (fileSize < 0 || fileSize % NODE_SIZE != 0) {
        return -1;
    }
    return static_cast<int>(fileSize / NODE_SIZE);
}

// Read a node from the binary file
bool readNode(fstream& file, int index, Node& node) {
    int numberOfNodes = totalNodes(file);
    if (numberOfNodes < 0 || index < 0 || index >= numberOfNodes) {
        return false;
    }
    file.clear();
    file.seekg(
        static_cast<streamoff>(index) * NODE_SIZE,
        ios::beg
    );
    if (file.fail()) {
        return false;
    }
    file.read(
        reinterpret_cast<char*>(node.values),
        NODE_SIZE
    );
    return !file.fail();
}

// Write a node into the binary file
bool writeNode(fstream& file, int index, const Node& node) {
    int numberOfNodes = totalNodes(file);
    if (numberOfNodes < 0 || index < 0 || index >= numberOfNodes) {
        return false;
    }
    file.clear();
    file.seekp(
        static_cast<streamoff>(index) * NODE_SIZE,
        ios::beg
    );
    if (file.fail()) {
        return false;
    }
    file.write(
        reinterpret_cast<const char*>(node.values),
        NODE_SIZE
    );
    file.flush();
    return !file.fail();
}

// Get the first available free node
int getFreeNode(fstream& file) {
    // Node 0 stores the index of the first free node
    Node head;
    if (!readNode(file, 0, head)) {
        return -1;
    }
    int freeIndex = head.values[1];
    // No free nodes available
    if (freeIndex <= 0) {
        return -1;
    }

    // Read the first free node
    Node freeNode;
    if (!readNode(file, freeIndex, freeNode)) {
        return -1;
    }

    // Prepare the updated head
    head.values[1] = freeNode.values[1];

    // Clear the allocated node
    if (!writeNode(file, freeIndex, blankNode())) {
        return -1;
    }

    // Update node 0 to point to the next free node
    if (!writeNode(file, 0, head)) {
        return -1;
    }
    return freeIndex;
}

// Return a node to the free-node list
bool releaseNode(fstream& file, int index) {
    int numberOfNodes = totalNodes(file);
    // Node 0 is reserved for metadata
    if (numberOfNodes < 0 || index <= 0 || index >= numberOfNodes) {
        return false;
    }
    // Read node 0
    Node head;
    if (!readNode(file, 0, head)) {
        return false;
    }

    // Check whether the node is already in the free list
    int current = head.values[1];
    while (current != -1) {
        if (current == index) {
            return false;
        }
        Node currentNode;
        if (!readNode(file, current, currentNode)) {
            return false;
        }
        current = currentNode.values[1];
    }

    // Create a free node that points to the previous first free node
    Node freedNode = blankNode();

    freedNode.values[1] = head.values[1];

    // Write the released node
    if (!writeNode(file, index, freedNode)) {
        return false;
    }

    // Update node 0 to point to the newly released node
    head.values[1] = index;

    return writeNode(file, 0, head);
}

// Create an index file with a linked list of free nodes
void CreateIndexFileFile(string filename, int numberOfRecords) {

    // Node 0 is reserved for metadata.
    // Node 1 is the initial root node.
    if (numberOfRecords < 2) {
        cout << "Error: The index file must contain at least 2 nodes."
             << endl;
        return;
    }

    ofstream out(
        filename.c_str(),
        ios::out | ios::binary | ios::trunc
    );

    if (!out.is_open()) {
        cout << "Error: Cannot create file " << filename << endl;
        return;
    }

    for (int i = 0; i < numberOfRecords; i++) {

        Node n = blankNode();
        // Node 0 stores the first free node index.
        if (i == 0) {
            n.values[1] = 1;
        }

        // Other nodes are linked together in the free list.
        else {
            n.values[1] =
                (i + 1 < numberOfRecords) ? i + 1 : -1;
        }

        out.write(reinterpret_cast<const char*>(n.values),NODE_SIZE);

        if (!out) {
            cout << "Error: Failed to write node " << i << endl;
            out.close();
            return;
        }
    }
    out.close();
    cout << "Index file created successfully." << endl;
}

// Display all nodes in the index file
void DisplayIndexFileContent(string filename) {

    fstream file;
    if (!openIndexFile(file, filename)) {
        cout << "Error: Cannot open file " << filename << endl;
        return;
    }

    int numberOfNodes = totalNodes(file);

    if (numberOfNodes < 0) {
        cout << "Error: Invalid index file." << endl;
        file.close();
        return;
    }

    cout << "\nIndex File Content:\n";
    for (int i = 0; i < numberOfNodes; i++) {

        Node node;

        if (!readNode(file, i, node)) {
            cout << "Error reading node " << i << endl;
            break;
        }
        cout << "Node " << i << ": ";
        
        for (int j = 0; j < 11; j++) {
            cout << node.values[j];
            if (j < 10) {
                cout << " ";
            }
        }
        cout << endl;
    }
    file.close();
}
