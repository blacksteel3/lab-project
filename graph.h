#include <stdbool.h>

typedef struct {
    char *name;
    int x;
    int y;
} Node;

typedef struct {
    int u;
    int v;
    int w;
} Edge;

bool addNode(const char *name, int x, int y);
bool addEdge(int u, int v, int w);