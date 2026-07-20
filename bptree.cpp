#include "bptree.h"
#include <iostream>
#include <cstring>
#include <algorithm>

BPTree::BPTree(const std::string& filename) : filename(filename), root_offset(-1), free_offset(-1) {
    file.open(filename, std::ios::in | std::ios::out | std::ios::binary);
    
    if (!file) {
        // File doesn't exist, create it
        file.open(filename, std::ios::out | std::ios::binary);
        file.close();
        file.open(filename, std::ios::in | std::ios::out | std::ios::binary);
        
        // Initialize file header
        file.seekp(0);
        file.write(reinterpret_cast<const char*>(&root_offset), sizeof(int));
        file.write(reinterpret_cast<const char*>(&free_offset), sizeof(int));
        
        // Create root node
        BPTreeNode root(true);
        root_offset = allocateNode();
        writeNode(root_offset, root);
        
        // Update header
        file.seekp(0);
        file.write(reinterpret_cast<const char*>(&root_offset), sizeof(int));
        file.write(reinterpret_cast<const char*>(&free_offset), sizeof(int));
    } else {
        // Read existing header
        file.seekg(0);
        file.read(reinterpret_cast<char*>(&root_offset), sizeof(int));
        file.read(reinterpret_cast<char*>(&free_offset), sizeof(int));
    }
}

BPTree::~BPTree() {
    // Update header before closing
    file.seekp(0);
    file.write(reinterpret_cast<const char*>(&root_offset), sizeof(int));
    file.write(reinterpret_cast<const char*>(&free_offset), sizeof(int));
    file.close();
}

void BPTree::writeNode(int offset, const BPTreeNode& node) {
    file.seekp(sizeof(int) * 2 + offset * sizeof(BPTreeNode));
    file.write(reinterpret_cast<const char*>(&node), sizeof(BPTreeNode));
}

void BPTree::readNode(int offset, BPTreeNode& node) {
    file.seekg(sizeof(int) * 2 + offset * sizeof(BPTreeNode));
    file.read(reinterpret_cast<char*>(&node), sizeof(BPTreeNode));
}

int BPTree::allocateNode() {
    if (free_offset != -1) {
        int offset = free_offset;
        BPTreeNode node;
        readNode(offset, node);
        free_offset = node.next_leaf;  // Reuse next_leaf as free list pointer
        return offset;
    }
    
    // No free nodes, append at end
    file.seekp(0, std::ios::end);
    int offset = (file.tellp() - sizeof(int) * 2) / sizeof(BPTreeNode);
    return offset;
}

void BPTree::freeNode(int offset) {
    BPTreeNode node;
    readNode(offset, node);
    node.next_leaf = free_offset;
    free_offset = offset;
    writeNode(offset, node);
}

void BPTree::insert(const std::string& key_str, int value) {
    KeyValue key(key_str, value);
    
    // If tree is empty
    BPTreeNode root;
    readNode(root_offset, root);
    
    if (root.key_count == DEFAULT_ORDER - 1) {
        // Root needs to be split
        BPTreeNode new_root(false);
        int new_root_offset = allocateNode();
        
        // Set old root as child of new root
        new_root.children[0] = root_offset;
        new_root.key_count = 0;
        root_offset = new_root_offset;
        
        splitLeaf(root_offset, new_root_offset, 0);
        
        // Update root
        writeNode(new_root_offset, new_root);
        file.seekp(0);
        file.write(reinterpret_cast<const char*>(&root_offset), sizeof(int));
    }
    
    // Find leaf node to insert
    int current_offset = root_offset;
    BPTreeNode current;
    readNode(current_offset, current);
    
    std::vector<int> path;
    while (!current.is_leaf) {
        path.push_back(current_offset);
        int i = 0;
        while (i < current.key_count && key < current.keys[i]) {
            i++;
        }
        current_offset = current.children[i];
        readNode(current_offset, current);
    }
    
    // Insert into leaf
    int pos = 0;
    while (pos < current.key_count && key < current.keys[pos]) {
        pos++;
    }
    
    // Check if key already exists
    if (pos < current.key_count && current.keys[pos] == key) {
        // Duplicate (key, value) pair, do nothing
        return;
    }
    
    // Make space and insert
    for (int i = current.key_count; i > pos; i--) {
        current.keys[i] = current.keys[i - 1];
    }
    current.keys[pos] = key;
    current.key_count++;
    
    writeNode(current_offset, current);
    
    // Handle overflow
    if (current.key_count == DEFAULT_ORDER - 1) {
        if (path.empty()) {
            // Root is leaf
            BPTreeNode new_root(false);
            int new_root_offset = allocateNode();
            
            new_root.children[0] = root_offset;
            new_root.key_count = 0;
            root_offset = new_root_offset;
            
            splitLeaf(current_offset, new_root_offset, 0);
            writeNode(new_root_offset, new_root);
            
            file.seekp(0);
            file.write(reinterpret_cast<const char*>(&root_offset), sizeof(int));
        } else {
            splitLeaf(current_offset, path.back(), 0);
        }
    }
}

std::vector<int> BPTree::find(const std::string& key_str) {
    std::vector<int> result;
    
    if (root_offset == -1) {
        return result;
    }
    
    // Find leaf node
    int current_offset = root_offset;
    BPTreeNode current;
    readNode(current_offset, current);
    
    while (!current.is_leaf) {
        KeyValue search_key(key_str, 0);
        int i = 0;
        while (i < current.key_count && search_key < current.keys[i]) {
            i++;
        }
        current_offset = current.children[i];
        readNode(current_offset, current);
    }
    
    // Search in leaf
    KeyValue search_key(key_str, 0);
    int pos = 0;
    while (pos < current.key_count && strcmp(current.keys[pos].key, key_str.c_str()) < 0) {
        pos++;
    }
    
    // Collect all values with this key
    while (pos < current.key_count && strcmp(current.keys[pos].key, key_str.c_str()) == 0) {
        result.push_back(current.keys[pos].value);
        pos++;
    }
    
    return result;
}

void BPTree::remove(const std::string& key_str, int value) {
    KeyValue key(key_str, value);
    
    if (root_offset == -1) {
        return;
    }
    
    // Find leaf node
    int current_offset = root_offset;
    BPTreeNode current;
    readNode(current_offset, current);
    
    std::vector<int> path;
    while (!current.is_leaf) {
        path.push_back(current_offset);
        int i = 0;
        while (i < current.key_count && key < current.keys[i]) {
            i++;
        }
        current_offset = current.children[i];
        readNode(current_offset, current);
    }
    
    // Find position in leaf
    int pos = -1;
    for (int i = 0; i < current.key_count; i++) {
        if (current.keys[i] == key) {
            pos = i;
            break;
        }
    }
    
    if (pos == -1) {
        // Key not found, nothing to delete
        return;
    }
    
    // Remove from leaf
    for (int i = pos; i < current.key_count - 1; i++) {
        current.keys[i] = current.keys[i + 1];
    }
    current.key_count--;
    writeNode(current_offset, current);
    
    // TODO: Handle underflow and redistribution
    // This is a simplified version - proper B+ Tree delete with underflow handling
    // would need to be implemented for a complete solution
}

// Split functions
void BPTree::splitLeaf(int leaf_offset, int parent_offset, int index) {
    BPTreeNode leaf, parent;
    readNode(leaf_offset, leaf);
    readNode(parent_offset, parent);
    
    // Create new leaf
    BPTreeNode new_leaf(true);
    int new_leaf_offset = allocateNode();
    
    int split_point = (DEFAULT_ORDER - 1) / 2;
    
    // Copy second half to new leaf
    for (int i = split_point; i < leaf.key_count; i++) {
        new_leaf.keys[i - split_point] = leaf.keys[i];
    }
    new_leaf.key_count = leaf.key_count - split_point;
    leaf.key_count = split_point;
    
    // Update links
    new_leaf.next_leaf = leaf.next_leaf;
    leaf.next_leaf = new_leaf_offset;
    
    // Write nodes
    writeNode(leaf_offset, leaf);
    writeNode(new_leaf_offset, new_leaf);
    
    // Insert into parent
    KeyValue middle_key = new_leaf.keys[0];
    
    // Make space in parent
    for (int i = parent.key_count; i > index; i--) {
        parent.keys[i] = parent.keys[i - 1];
        parent.children[i + 1] = parent.children[i];
    }
    parent.keys[index] = middle_key;
    parent.children[index + 1] = new_leaf_offset;
    parent.key_count++;
    
    writeNode(parent_offset, parent);
    
    // Handle parent overflow recursively
    if (parent.key_count == DEFAULT_ORDER - 1) {
        if (path.empty()) {
            // Parent is root, need to split root
            BPTreeNode new_root(false);
            int new_root_offset = allocateNode();
            
            new_root.children[0] = root_offset;
            new_root.key_count = 0;
            root_offset = new_root_offset;
            
            splitInternal(parent_offset, new_root_offset, 0);
            writeNode(new_root_offset, new_root);
            
            file.seekp(0);
            file.write(reinterpret_cast<const char*>(&root_offset), sizeof(int));
        } else {
            // Find parent's parent
            int grandparent_offset = path[path.size() - 2];
            splitInternal(parent_offset, grandparent_offset, 0);
        }
    }
}

void BPTree::splitInternal(int node_offset, int parent_offset, int index) {
    // Similar to splitLeaf but for internal nodes
    // Implementation would be needed for complete solution
}

// For debugging
void BPTree::printTree() {
    // Debug function - not needed for final solution
}