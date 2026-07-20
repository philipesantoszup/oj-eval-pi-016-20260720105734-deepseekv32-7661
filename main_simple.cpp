#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <unordered_map>
#include <algorithm>

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    unordered_map<string, set<int>> storage;
    int n;
    cin >> n;
    
    for (int i = 0; i < n; i++) {
        string command;
        cin >> command;
        
        if (command == "insert") {
            string key;
            int value;
            cin >> key >> value;
            storage[key].insert(value);
        } else if (command == "delete") {
            string key;
            int value;
            cin >> key >> value;
            auto it = storage.find(key);
            if (it != storage.end()) {
                it->second.erase(value);
                if (it->second.empty()) {
                    storage.erase(it);
                }
            }
        } else if (command == "find") {
            string key;
            cin >> key;
            auto it = storage.find(key);
            
            if (it == storage.end() || it->second.empty()) {
                cout << "null";
            } else {
                bool first = true;
                for (int val : it->second) {
                    if (!first) cout << " ";
                    cout << val;
                    first = false;
                }
            }
            cout << "\n";
        }
    }
    
    return 0;
}