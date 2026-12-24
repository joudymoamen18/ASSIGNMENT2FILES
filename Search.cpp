
#include "IndexFile.h"
#include <string>

using namespace std;

int SearchARecord(string filename, int RecordID)
{
    fstream file;

    if (!openIndexFile(file, filename))
        return -1;

    int numberOfNodes = totalNodes(file);

    if (numberOfNodes <= ROOT_INDEX)
    {
        file.close();
        return -1;
    }

    int currentNode = ROOT_INDEX;
    int steps = 0;

    while (steps < numberOfNodes)
    {
        ++steps;
        if (currentNode <= 0 || currentNode >= numberOfNodes)
        {
            file.close();
            return -1;
        }

        Node node;

        if (!readNode(file, currentNode, node))
        {
            file.close();
            return -1;
        }

        if (isLeaf(node))
        {
            for (int i = 0; i < MAX_KEYS; i++)
            {
                int key = getKey(node, i);

                if (key == EMPTY)
                    break;

                if (key == RecordID)
                {
                    int byteOffset = getValue(node, i);
                    file.close();
                    return byteOffset;
                }

                if (key > RecordID)
                    break;
            }

            file.close();
            return -1;
        }
        else if (node.values[0] == NON_LEAF)
        {
            bool childFound = false;

            for (int i = 0; i < MAX_KEYS; i++)
            {
                int key = getKey(node, i);

                if (key == EMPTY)
                    break;

                if (RecordID <= key)
                {
                    int childIndex = getValue(node, i);

                    if (childIndex <= 0 ||
                        childIndex >= numberOfNodes)
                    {
                        file.close();
                        return -1;
                    }

                    currentNode = childIndex;
                    childFound = true;
                    break;
                }
            }

            if (!childFound)
            {
                file.close();
                return -1;
            }
        }
        else
        {
            file.close();
            return -1;
        }
    }

    // Traversal exceeded node count (corrupted circular reference)
    file.close();
    return -1;
}
