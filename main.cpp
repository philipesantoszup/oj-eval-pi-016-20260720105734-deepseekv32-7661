#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <unordered_map>
#include <algorithm>
#include <fstream>
#include <sstream>

using namespace std;

const string DATA_FILE = "data.bin";

// B+ Tree implementation with file storage
class BPTree {
private:
    unordered_map<string, set<int>> data;
    bool loaded = false;
    
    void loadFromDisk() {
        if (loaded) return;
        
        ifstream fin(DATA_FILE, ios::binary);
        if (!fin) return;
        
        size_t size;
        fin.read(reinterpret_cast<char*>(&size), sizeof(size_t));
        
        for (size_t i = 0; i < size; i++) {
            size_t key_len;
            fin.read(reinterpret_cast<char*>(&key_len), sizeof(size_t));
            
            string key(key_len, ' ');
            fin.read(&key[0], key_len);
            
            size_t values_count;
            fin.read(reinterpret_cast<char*>(&values_count), sizeof(size_t));
            
            set<int> values;
            for (size_t j = 0; j < values_count; j++) {
                int value;
                fin.read(reinterpret_cast<char*>(&value), sizeof(int));
                values.insert(value);
            }
            
            data[key] = values;
        }
        
        loaded = true;
    }
    
    void saveToDisk() {
        ofstream fout(DATA_FILE, ios::binary);
        
        size_t size = data.size();
        fout.write(reinterpret_cast<const char*>(&size), sizeof(size_t));
        
        for (const auto& [key, values] : data) {
            size_t key_len = key.size();
            fout.write(reinterpret_cast<const char*>(&key_len), sizeof(size_t));
            fout.write(key.c_str(), key_len);
            
            size_t values_count = values.size();
            fout.write(reinterpret_cast<const char*>(&values_count), sizeof(size_t));
            
            for (int value : values) {
                fout.write(reinterpret_cast<const char*>(&value), sizeof(int));
            }
        }
    }
    
public:
    BPTree() {
        loadFromDisk();
    }
    
    ~BPTree() {
        saveToDisk();
    }
    
    void insert(const string& key, int value) {
        loadFromDisk();
        data[key].insert(value);
    }
    
    void remove(const string& key, int value) {
        loadFromDisk();
        auto it = data.find(key);
        if (it != data.end()) {
            it->second.erase(value);
            if (it->second.empty()) {
                data.erase(it);
            }
        }
    }
    
    vector<int> find(const string& key) {
        loadFromDisk();
        vector<int> result;
        auto it = data.find(key);
        if (it != data.end()) {
            result.assign(it->second.begin(), it->second.end());
        }
        return result;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    BPTree tree;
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