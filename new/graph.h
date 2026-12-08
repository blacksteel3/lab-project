#ifndef GRAPH_H
#define GRAPH_H

#include <stdbool.h>

/* A building, as written in the sample data in main.c. */
typedef struct {
    const char *name;
    int x;
    int y;
} Node;

/* A walking path between two buildings (u and v are building indexes, w is metres). */
typedef struct {
    int u;
    int v;
    int w;
} Edge;

/* Set up an empty campus that can hold up to maxNodes buildings.
   Calling it again clears the old campus (used for "reload sample"). */
bool initGraph(int maxNodes);

/* Release all memory. Call once before the program ends. */
void freeGraph(void);

/* x and y are the building's column and row on the map.
   Pass -1, -1 to let the program pick a free spot. */
bool addNode(const char *name, int x, int y);
bool addEdge(int u, int v, int w);

/* Look a building up by name (any letter case) or by its list number ("3").
   Returns its index (0, 1, 2...) or -1 if there is no such building. */
int findNode(const char *text);

int nodeCount(void);
void listNodes(void);

/* Print the ASCII map of the campus. */
void showMap(void);

/* Run Dijkstra from s to t, print the steps, the map with the route, and the route itself. */
void findShortestRoute(int s, int t);

#endif