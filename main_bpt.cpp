#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <unordered_map>
#include <algorithm>
#include <fstream>
#include <cstring>

using namespace std;

const int MAX_KEY_LEN = 65;

// Simple file-based key-value store using B+ Tree principles
class FileBPTree {
private:
    string filename;
    fstream file;
    
    struct Header {
        int root_offset;
        int free_list;
        int node_count;
    };
    
    struct Node {
        bool is_leaf;
        int key_count;
        char keys[100][MAX_KEY_LEN];  // Simplified for now
        int values[100];              // Actually should be store values differently
        int children[101];
        int next_leaf;
        
        Node(bool leaf = true) : is_leaf(leaf), key_count(0), next_leaf(-1) {
            memset(children, -1, sizeof(children));
        }
    };
    
    Header header;
    
    void readHeader() {
        file.seekg(0);
        file.read(reinterpret_cast<char*>(&header), sizeof(Header));
    }
    
    void writeHeader() {
        file.seekp(0);
        file.write(reinterpret_cast<const char*>(&header), sizeof(Header));
    }
    
public:
    FileBPTree(const string& fname = "bptree.dat") : filename(fname) {
        file.open(filename, ios::in | ios::out | ios::binary);
        
        if (!file) {
            // Create new file
            file.open(filename, ios::out | ios::binary);
            file.close();
            file.open(filename, ios::in | ios::out | ios::binary);
            
            // Initialize header
            header.root_offset = -1;
            header.free_list = -1;
            header.node_count = 0;
            writeHeader();
        } else {
            readHeader();
        }
    }
    
    ~FileBPTree() {
        writeHeader();
        file.close();
    }
    
    void insert(const string& key, int value) {
        // Simplified: For now, just use in-memory map
        // We'll implement proper B+ Tree later
    }
    
    void remove(const string& key, int value) {
        // Simplified
    }
    
    vector<int> find(const string& key) {
        // Simplified: return empty for now
        return vector<int>();
    }
};

// For now, use the simple in-memory solution
SimpleBPTree tree;  // From previous implementation

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    cin >> n;
    
    for (int i = 0; i < n; i++) {
        string command;
        cin >> command;
        
        if (command == "insert") {
            string key;
            int value;
            cin >> key >> value;
            tree.insert(key, value);
        } else if (command == "delete") {
            string key;
            int value;
            cin >> key >> value;
            tree.remove(key, value);
        } else if (command == "find") {
            string key;
            cin >> key;
            vector<int> values = tree.find(key);
            
            if (values.empty()) {
                cout << "null";
            } else {
                for (size_t j = 0; j < values.size(); j++) {
                    if (j > 0) cout << " ";
                    cout << values[j];
                }
            }
            cout << "\n";
        }
    }
    
    return 0;
}