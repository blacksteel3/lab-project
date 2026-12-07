#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <limits.h>
#include "graph.h"
#include "heap.h"

typedef struct {
    char *name;
    int index;
} IName;

typedef struct {
    int to;
    int w;
} Edge2;

typedef struct {
    int size;
    Edge2 *connected;
} Adj;

typedef struct {
    int x;
    int y;
} Pos;

typedef struct {
    int *dist;
    int *parent;
    int *order;
    long long work;
    char **trace;
} Result;

IName *names;
Adj *adj;
Pos *pos;
int names_used;
int N_VERTICES;

bool addNode(const char *name, int x, int y) {
    if (strlen(name) == 0) {
        printf("Empty name rejected.\n");
        return false;
    }

    for (int i=0; i<names_used; i++) {
        if (strcmp(name, names[i].name) == 0) {
            printf("Duplicate building \"%s\" ignored.", name);
            return false;
        }
    }

    names[names_used].name = name;
    names[names_used].index = names_used;
    
    Edge2 *connected = malloc(N_VERTICES-1, sizeof(Edge2));
    adj[names_used].size = 0;
    adj[names_used].connected = connected;

    pos[names_used].x = x;
    pos[names_used].y = y;
    names_used++;

    return true;
}

bool addEdge(int u, int v, int w) {
    if (u == v) {
        printf("A path from a building to itself is meaningless.\n");
        return false;
    }

    if (w <= 0) {
        printf("Distance must be a positive number.\n");
        return false;
    }

    int found = 0;
    for (int i=0; i<names_used; i++) {
        if (names[i].index == u) {
            found++;
        }
        if (names[i].index == v) {
            found++;
        }
    }

    if (found != 2) {
        prinf("Unknown building. Use a name or number from the list (option 1).\n");
        return false;
    }

    Edge2 *connected = adj[u].connected;

    for (int i=0; i<adj[u].size; i++) {
        if (connected[i].to == v) {
            if (connected[i].w >= w) {
                connected[i].w = w;
                printf("Path already existed; updated to shorter distance %d m.\n", w);
                
                Edge2 *connected2 = adj[v].connected;
                for (int j=0; j<adj[v].size; j++) {
                    if (connected2[j].to == u) {
                        connected2[j].w = w;
                    }
                }

            } else {
                printf("Path already exists at %d m; kept the shorter one.\n", connected[i].w);
            }
            return true;
        }
    }

    connected[adj[u].size].to = v;
    connected[adj[u].size].w = w;
    adj[u].size++;

    connected = adj[v].connected;
    connected[adj[v].size].to = u;
    connected[adj[v].size].w = w;
    adj[v].size++;

    return true;
}

Result* dijkstra(int s, int t) {
    Result *r = malloc(sizeof(Result));
    r->dist = malloc(N_VERTICES * sizeof(int));
    for (int i=0; i<N_VERTICES; i++) {
        r->dist[i] = INT_MAX;
    }

    r->parent = malloc(N_VERTICES * sizeof(int));
    for (int i=0; i<N_VERTICES; i++) {
        r->parent[i] = -1;
    }

    bool *done = malloc(N_VERTICES * sizeof(bool));
    for (int i=0; i<N_VERTICES; i++) {
        done[i] = false;
    }

    Heap *pq = createHeap(N_VERTICES * sizeof(Pair *));
    r->dist[s] = 0;
    pq->push2(pq, 0, s);

    while (!pq->empty(pq)) {
        Pair *current = pq->top(pq);
        int d = current->first, u = current->second;
        pq->pop(pq);
        if (done[u]) {
            continue;
        }

        done[u] = true;
        r->work++;
        r->order;
    }
}

void start(int nodes_count) {
    names = malloc(nodes_count * sizeof(IName));
    adj = malloc(nodes_count * sizeof(Adj));
    pos = malloc(nodes_count * sizeof(Pos));
    names_used = 0;
    N_VERTICES = nodes_count;
}

