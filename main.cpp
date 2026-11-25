#include "main.hpp"
#include <iostream>
#include <vector>
#include <unordered_map>
#include <algorithm>
using namespace std;

class Map {
    vector<string> names;
    vector<pair<int,int>> pos;
    vector<vector<Edge>> adj;
    unordered_map<string,int> index;

    Map() {}

    Map(vector<Node> &nodes, vector<vector<Edge>> &edges) {
        addMultiple(nodes, edges);
    }

    bool add(Node &node, vector<Edge> &edges) {
        if (node.name.empty()) {
            cout << "Empty name rejected." << endl;
            return false;
        }

        if (find(names.begin(), names.end(), node.name) != names.end()) {
            cout << "Duplicate building \"" << node.name << "\" ignored." << endl;
            return false;
        }
    }

    void addMultiple(vector<Node> &nodes, vector<vector<Edge>> &edges) {
        if (nodes.size() != edges.size()) {
            cout << "Nodes and edges data size does not match" << endl;
            return;
        }

        for (int i=0; i<nodes.size(); i++) {
            add(nodes[i], edges[i]);
        }
    } 
};


int main() {
    cout << "Hello World" << endl;
    return 0;
}
