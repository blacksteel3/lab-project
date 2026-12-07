#include <stdio.h>
#include "graph.h"

Node locations[] = {
    {"Main Gate", 0, 9},
    {"Admin Building", 16, 3},
    {"Library", 44, 0},
    {"Academic Block A", 38, 6},
    {"Academic Block B", 62, 3},
    {"Cafeteria", 20, 12},
    {"Lab Building", 64, 9},
    {"Auditorium", 82, 12},
    {"Hostel", 14, 18},
    {"Sports Complex", 62, 18},
    {"Mosque", 44, 15},
    {"Annex (Closed)", 80, 0}
};

Edge paths[] = {
    {0, 1, 120},
    {0, 8, 300},
    {1, 2, 90},
    {1, 3, 150},
    {2, 3, 60},
    {2, 5, 110},
    {3, 4, 80},
    {3, 6, 200},
    {4, 6, 70},
    {4, 7, 130},
    {5, 8, 140},
    {5, 10, 50},
    {8, 9, 100},
    {10, 9, 90},
    {7, 9, 220},
    {6, 7, 160}
};

void loadData() {
    int n = sizeof(locations) / sizeof(locations[0]);
    for (int i=0; i<n; i++) {
        addNode(locations[i].name, locations[i].x, locations[i].y);
    }

    n = sizeof(paths) / sizeof(paths[0]);
    for (int i=0; i<n; i++) {
        addEdge(paths[i].u, paths[i].v, paths[i].w);
    }
}

int main() {
    loadData();

    return 0;
}