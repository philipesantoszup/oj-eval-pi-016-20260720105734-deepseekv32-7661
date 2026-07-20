#ifndef BPTREE_H
#define BPTREE_H

#include <string>
#include <vector>
#include <fstream>
#include <cstring>
#include <algorithm>

const int MAX_KEY_LENGTH = 64;
const int DEFAULT_ORDER = 100;  // Adjust based on performance

struct KeyValue {
    char key[MAX_KEY_LENGTH + 1];
    int value;
    
    KeyValue() {
        key[0] = '\0';
        value = 0;
    }
    
    KeyValue(const std::string& k, int v) {
        strncpy(key, k.c_str(), MAX_KEY_LENGTH);
        key[MAX_KEY_LENGTH] = '\0';
        value = v;
    }
    
    bool operator<(const KeyValue& other) const {
        int cmp = strcmp(key, other.key);
        if (cmp != 0) return cmp < 0;
        return value < other.value;
    }
    
    bool operator==(const KeyValue& other) const {
        return strcmp(key, other.key) == 0 && value == other.value;
    }
};

struct BPTreeNode {
    bool is_leaf;
    int key_count;
    KeyValue keys[DEFAULT_ORDER];
    int children[DEFAULT_ORDER + 1];  // For internal nodes: child offsets
    int next_leaf;  // For leaf nodes: next leaf offset
    
    BPTreeNode(bool leaf = true) : is_leaf(leaf), key_count(0), next_leaf(-1) {
        memset(children, -1, sizeof(children));
    }
};

class BPTree {
private:
    std::fstream file;
    std::string filename;
    int root_offset;
    int free_offset;
    
    // Helper functions
    void writeNode(int offset, const BPTreeNode& node);
    void readNode(int offset, BPTreeNode& node);
    int allocateNode();
    void freeNode(int offset);
    
    // Tree operations
    void insertInternal(int parent_offset, const KeyValue& key, int child_offset);
    void removeInternal(int node_offset, const KeyValue& key);
    
    // Split and merge
    void splitLeaf(int leaf_offset, int parent_offset, int index);
    void splitInternal(int node_offset, int parent_offset, int index);
    void borrowFromLeft(int node_offset, int parent_offset, int index);
    void borrowFromRight(int node_offset, int parent_offset, int index);
    void mergeNodes(int left_offset, int right_offset, int parent_offset, int index);
    
public:
    BPTree(const std::string& filename = "bptree.dat");
    ~BPTree();
    
    void insert(const std::string& key, int value);
    void remove(const std::string& key, int value);
    std::vector<int> find(const std::string& key);
    
    // For debugging
    void printTree();
};

#endif // BPTREE_H