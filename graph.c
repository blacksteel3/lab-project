#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <limits.h>
#include "graph.h"
#include "heap.h"

#define NAME_LEN 50
#define INF INT_MAX

/* ---------- data stored for the campus ---------- */

typedef struct {
    char name[NAME_LEN];
} IName;

typedef struct {
    int to;     /* building at the other end of the path */
    int w;      /* length in metres */
} Edge2;

typedef struct {
    int size;           /* how many paths this building has */
    Edge2 *connected;   /* the paths themselves */
} Adj;

typedef struct {
    int x;
    int y;
} Pos;

/* What Dijkstra produces. */
typedef struct {
    int *dist;          /* shortest known distance from the start */
    int *parent;        /* previous building on the shortest path (-1 = none) */
    long long work;     /* how many buildings were settled */
} Result;

static IName *names = NULL;
static Adj *adj = NULL;
static Pos *pos = NULL;
static int names_used = 0;      /* buildings added so far */
static int N_VERTICES = 0;      /* maximum number of buildings */

/* ---------- small helpers ---------- */

static int minInt(int a, int b) {
    return a < b ? a : b;
}

static int maxInt(int a, int b) {
    return a > b ? a : b;
}

/* Copy src into dst without leading/trailing spaces (dst holds at most size-1 characters). */
static void trimCopy(const char *src, char *dst, int size) {
    while (*src != '\0' && isspace((unsigned char)*src)) {
        src++;
    }
    int len = (int)strlen(src);
    while (len > 0 && isspace((unsigned char)src[len - 1])) {
        len--;
    }
    if (len > size - 1) {
        len = size - 1;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

/* Compare two names ignoring upper/lower case. */
static bool sameName(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return false;
        }
        a++;
        b++;
    }
    return *a == *b;
}

/* True if the text is only digits, like "12". */
static bool isNumber(const char *s) {
    if (*s == '\0') {
        return false;
    }
    for (; *s != '\0'; s++) {
        if (!isdigit((unsigned char)*s)) {
            return false;
        }
    }
    return true;
}

/* Length of the path u-v, or -1 if there is none. */
static int edgeWeight(int u, int v) {
    for (int i = 0; i < adj[u].size; i++) {
        if (adj[u].connected[i].to == v) {
            return adj[u].connected[i].w;
        }
    }
    return -1;
}

/* ---------- setting up the campus ---------- */

void freeGraph(void) {
    if (adj != NULL) {
        for (int i = 0; i < names_used; i++) {
            free(adj[i].connected);
        }
    }
    free(names);
    free(adj);
    free(pos);
    names = NULL;
    adj = NULL;
    pos = NULL;
    names_used = 0;
    N_VERTICES = 0;
}

bool initGraph(int maxNodes) {
    freeGraph();    /* forget any earlier campus */

    if (maxNodes <= 0) {
        printf("The campus must hold at least one building.\n");
        return false;
    }

    names = calloc(maxNodes, sizeof(IName));
    adj = calloc(maxNodes, sizeof(Adj));
    pos = calloc(maxNodes, sizeof(Pos));
    if (names == NULL || adj == NULL || pos == NULL) {
        printf("Out of memory.\n");
        freeGraph();
        return false;
    }

    N_VERTICES = maxNodes;
    names_used = 0;
    return true;
}

/* Pick the first free spot on the map grid (rows 3 apart, columns 22 apart). */
static void autoPlace(int *x, int *y) {
    for (int yy = 0; yy <= 21; yy += 3) {
        for (int xx = 0; xx <= 76; xx += 22) {
            bool clash = false;
            for (int i = 0; i < names_used; i++) {
                if (abs(pos[i].y - yy) < 2 && xx < pos[i].x + 22 && pos[i].x < xx + 22) {
                    clash = true;
                }
            }
            if (!clash) {
                *x = xx;
                *y = yy;
                return;
            }
        }
    }
    /* No free spot left: reuse the grid, buildings may overlap a little. */
    *x = (names_used * 22) % 78;
    *y = (names_used * 3) % 21;
}

bool addNode(const char *name, int x, int y) {
    if (names == NULL) {
        printf("Campus is not set up yet (call initGraph first).\n");
        return false;
    }

    char clean[NAME_LEN];
    trimCopy(name, clean, NAME_LEN);

    if (clean[0] == '\0') {
        printf("Empty name rejected.\n");
        return false;
    }

    if (isNumber(clean)) {
        /* A name like "3" would clash with building number 3. */
        printf("A building name cannot be only digits.\n");
        return false;
    }

    for (int i = 0; i < names_used; i++) {
        if (sameName(clean, names[i].name)) {
            printf("Duplicate building \"%s\" ignored.\n", clean);
            return false;
        }
    }

    if (names_used >= N_VERTICES) {
        printf("Campus is full (%d buildings).\n", N_VERTICES);
        return false;
    }

    /* Room for a path to every other building. */
    Edge2 *connected = calloc(N_VERTICES, sizeof(Edge2));
    if (connected == NULL) {
        printf("Out of memory.\n");
        return false;
    }

    if (x < 0 || y < 0) {
        autoPlace(&x, &y);
    }

    strcpy(names[names_used].name, clean);
    adj[names_used].size = 0;
    adj[names_used].connected = connected;
    pos[names_used].x = x;
    pos[names_used].y = y;
    names_used++;

    return true;
}

bool addEdge(int u, int v, int w) {
    if (u < 0 || u >= names_used || v < 0 || v >= names_used) {
        printf("Unknown building. Use a name or number from the list (option 1).\n");
        return false;
    }

    if (u == v) {
        printf("A path from a building to itself is meaningless.\n");
        return false;
    }

    if (w <= 0) {
        printf("Distance must be a positive number.\n");
        return false;
    }

    /* Does this path exist already? Then keep the shorter length. */
    for (int i = 0; i < adj[u].size; i++) {
        if (adj[u].connected[i].to == v) {
            if (w < adj[u].connected[i].w) {
                adj[u].connected[i].w = w;
                for (int j = 0; j < adj[v].size; j++) {
                    if (adj[v].connected[j].to == u) {
                        adj[v].connected[j].w = w;
                    }
                }
                printf("Path already existed; updated to shorter distance %d m.\n", w);
            } else {
                printf("Path already exists at %d m; kept the shorter one.\n",
                       adj[u].connected[i].w);
            }
            return true;
        }
    }

    /* New path: walking works both ways, so store it at both ends. */
    adj[u].connected[adj[u].size].to = v;
    adj[u].connected[adj[u].size].w = w;
    adj[u].size++;

    adj[v].connected[adj[v].size].to = u;
    adj[v].connected[adj[v].size].w = w;
    adj[v].size++;

    return true;
}

int findNode(const char *text) {
    if (names == NULL) {
        return -1;
    }

    char clean[NAME_LEN];
    trimCopy(text, clean, NAME_LEN);
    if (clean[0] == '\0') {
        return -1;
    }

    for (int i = 0; i < names_used; i++) {
        if (sameName(clean, names[i].name)) {
            return i;
        }
    }

    /* Not a name? Maybe a list number such as "3". */
    if (isNumber(clean)) {
        long k = strtol(clean, NULL, 10);
        if (k >= 1 && k <= names_used) {
            return (int)(k - 1);
        }
    }
    return -1;
}

int nodeCount(void) {
    return names_used;
}

void listNodes(void) {
    if (names_used == 0) {
        printf("  Campus is empty.\n");
        return;
    }

    for (int i = 0; i < names_used; i++) {
        printf("  %-3d %-20s ", i + 1, names[i].name);
        if (adj[i].size == 0) {
            printf("(no connections)");
        }
        for (int j = 0; j < adj[i].size; j++) {
            printf("[%s %dm] ", names[adj[i].connected[j].to].name, adj[i].connected[j].w);
        }
        printf("\n");
    }
}

/* ---------- ASCII map ---------- */
/* Every building is a label like "(3)Library" at its x,y position.
   Every path is drawn with straight horizontal and vertical pieces ("Seg"). */

#define MAP_W 100       /* map width in characters */
#define MAP_H 60        /* maximum map height in rows */
#define LABEL_MAX 20    /* longest label drawn on the map */

typedef struct {
    int x1, y1, x2, y2;     /* one straight horizontal or vertical piece of line */
} Seg;

typedef struct {
    int u, v;               /* the path between buildings u and v (u < v) */
    int count;              /* how many pieces it is made of (0 to 3) */
    Seg seg[3];
} MapEdge;

static char grid[MAP_H][MAP_W];     /* the characters that get printed */
static char isLabel[MAP_H][MAP_W];  /* 1 where a building label sits */
static char vUsed[MAP_H][MAP_W];    /* 1 where a vertical line already runs */
static int mapH;                    /* number of rows in use */

/* Build the label text for building i, e.g. "(3)Library".
   The brackets show its role: ( ) normal, < > start, [ ] destination, { } on the route. */
static void labelText(int i, char open, char close, char *out) {
    char full[NAME_LEN + 16];
    snprintf(full, sizeof(full), "%c%d%c%s", open, i + 1, close, names[i].name);
    if (strlen(full) > LABEL_MAX) {
        full[LABEL_MAX - 2] = '\0';
        strcat(full, "..");
    }
    strcpy(out, full);
}

static int labelLen(int i) {
    char text[LABEL_MAX + 1];
    labelText(i, '(', ')', text);
    return (int)strlen(text);
}

static void put(int x, int y, char ch) {
    if (x >= 0 && x < MAP_W && y >= 0 && y < mapH) {
        grid[y][x] = ch;
    }
}

/* Is column x free of labels and other vertical lines from row y1 to y2? */
static bool vFree(int x, int y1, int y2) {
    if (y1 > y2) {
        int temp = y1;
        y1 = y2;
        y2 = temp;
    }
    for (int y = y1; y <= y2; y++) {
        if (x < 0 || x >= MAP_W || y < 0 || y >= mapH || vUsed[y][x] || isLabel[y][x]) {
            return false;
        }
    }
    return true;
}

/* Remember that a vertical line runs in column x from row y1 to y2. */
static void markV(int x, int y1, int y2) {
    for (int y = minInt(y1, y2); y <= maxInt(y1, y2); y++) {
        if (x >= 0 && x < MAP_W && y >= 0 && y < mapH) {
            vUsed[y][x] = 1;
        }
    }
}

static void addSeg(MapEdge *me, int x1, int y1, int x2, int y2) {
    Seg *q = &me->seg[me->count++];
    q->x1 = x1;
    q->y1 = y1;
    q->x2 = x2;
    q->y2 = y2;
}

/* Draw one piece of line. A normal path uses - and |, the route uses = and #.
   Where lines cross, + (or # for the route) is drawn. */
static void drawSeg(const Seg *q, char hc, char vc, bool isRoute) {
    if (q->y1 == q->y2) {
        for (int x = minInt(q->x1, q->x2); x <= maxInt(q->x1, q->x2); x++) {
            char o = (x >= 0 && x < MAP_W && q->y1 >= 0 && q->y1 < mapH) ? grid[q->y1][x] : ' ';
            char ch;
            if (o == '|' || o == '+') {
                ch = (isRoute && o == '|') ? '#' : '+';
            } else if (o == '#') {
                ch = '#';
            } else {
                ch = hc;
            }
            put(x, q->y1, ch);
        }
    } else {
        for (int y = minInt(q->y1, q->y2); y <= maxInt(q->y1, q->y2); y++) {
            char o = (q->x1 >= 0 && q->x1 < MAP_W && y >= 0 && y < mapH) ? grid[y][q->x1] : ' ';
            char ch;
            if (o == '-' || o == '+') {
                ch = isRoute ? '#' : '+';
            } else {
                ch = vc;
            }
            put(q->x1, y, ch);
        }
    }
}

/* Sort paths by (u, v) so drawing order does not depend on how they were added. */
static int compareEdges(const void *p, const void *q) {
    const MapEdge *a = p;
    const MapEdge *b = q;
    if (a->u != b->u) {
        return a->u - b->u;
    }
    return a->v - b->v;
}

static bool isRouteEdge(int u, int v, const int *route, int routeLen) {
    for (int i = 1; i < routeLen; i++) {
        if (minInt(route[i - 1], route[i]) == u && maxInt(route[i - 1], route[i]) == v) {
            return true;
        }
    }
    return false;
}

static bool isOnRoute(int i, const int *route, int routeLen) {
    for (int k = 0; k < routeLen; k++) {
        if (route[k] == i) {
            return true;
        }
    }
    return false;
}

/* Print the map. route[0..routeLen-1] is highlighted; s and t mark start and destination
   (pass NULL, 0, -1, -1 for a plain map). */
static void drawMap(const int *route, int routeLen, int s, int t) {
    int n = names_used;
    if (n == 0) {
        printf("  Campus is empty.\n");
        return;
    }

    mapH = 1;
    for (int i = 0; i < n; i++) {
        mapH = maxInt(mapH, pos[i].y + 2);
    }
    if (mapH > MAP_H) {
        mapH = MAP_H;
    }
    memset(grid, ' ', sizeof(grid));
    memset(isLabel, 0, sizeof(isLabel));
    memset(vUsed, 0, sizeof(vUsed));

    /* Mark where the labels are, so lines avoid them. */
    for (int i = 0; i < n; i++) {
        int len = labelLen(i);
        for (int k = 0; k < len; k++) {
            int x = pos[i].x + k;
            int y = pos[i].y;
            if (x >= 0 && x < MAP_W && y >= 0 && y < mapH) {
                isLabel[y][x] = 1;
            }
        }
    }

    /* ---- Work out the shape of every path once. */
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += adj[i].size;
    }
    total /= 2;
    MapEdge *edges = calloc(total > 0 ? total : 1, sizeof(MapEdge));
    if (edges == NULL) {
        printf("Out of memory.\n");
        return;
    }

    int ne = 0;
    for (int u = 0; u < n; u++) {
        for (int k = 0; k < adj[u].size; k++) {
            int other = adj[u].connected[k].to;
            if (u > other) {
                continue;   /* each path is stored at both ends; draw it once */
            }

            MapEdge *me = &edges[ne++];
            me->u = u;
            me->v = other;
            me->count = 0;

            int a = u, b = other;
            if (pos[a].x > pos[b].x) {      /* a = the left building, b = the right one */
                int temp = a;
                a = b;
                b = temp;
            }
            int ax = pos[a].x, ay = pos[a].y, bx = pos[b].x, by = pos[b].y;
            int aend = ax + labelLen(a) - 1;    /* last column of a's label */

            if (ay == by && bx > aend + 1) {
                /* same row: one straight line */
                addSeg(me, aend + 1, ay, bx - 1, by);
            } else if (bx - aend >= 5) {
                /* room between them: right, up/down, right */
                int xv = -1;
                for (int x = bx - 2; x >= aend + 2; x--) {
                    if (vFree(x, ay, by)) {
                        xv = x;
                        break;
                    }
                }
                if (xv < 0) {
                    xv = bx - 2;
                }
                addSeg(me, aend + 1, ay, xv, ay);
                addSeg(me, xv, ay, xv, by);
                addSeg(me, xv, by, bx - 1, by);
                markV(xv, ay, by);
            } else {
                /* labels overlap in columns: go down the side of b */
                int xv = bx + 2;
                int blen = labelLen(b);
                int lo = minInt(ay, by) + 1;
                int hi = maxInt(ay, by) - 1;
                for (int x = bx + 2; x < bx + blen - 1; x += 2) {
                    if (vFree(x, lo, hi)) {
                        xv = x;
                        break;
                    }
                }
                if (aend >= xv) {
                    if (lo <= hi) {
                        addSeg(me, xv, lo, xv, hi);
                    }
                } else {
                    int ye = (by > ay) ? by - 1 : by + 1;
                    addSeg(me, aend + 1, ay, xv, ay);
                    addSeg(me, xv, ay, xv, ye);
                }
                for (int q = 0; q < me->count; q++) {
                    if (me->seg[q].x1 == me->seg[q].x2) {
                        markV(xv, me->seg[q].y1, me->seg[q].y2);
                    }
                }
            }
        }
    }
    qsort(edges, ne, sizeof(MapEdge), compareEdges);

    /* ---- Normal paths first, then the route on top of them. */
    for (int e = 0; e < ne; e++) {
        if (!isRouteEdge(edges[e].u, edges[e].v, route, routeLen)) {
            for (int q = 0; q < edges[e].count; q++) {
                drawSeg(&edges[e].seg[q], '-', '|', false);
            }
        }
    }

    for (int e = 0; e < ne; e++) {
        if (!isRouteEdge(edges[e].u, edges[e].v, route, routeLen)) {
            continue;
        }
        MapEdge *me = &edges[e];
        for (int q = 0; q < me->count; q++) {
            drawSeg(&me->seg[q], '=', '#', true);
        }

        /* Write the distance, e.g. "120m", on the longest horizontal piece
           (or next to a vertical piece if there is no room). */
        char w[16];
        snprintf(w, sizeof(w), "%dm", edgeWeight(me->u, me->v));
        int wl = (int)strlen(w);

        const Seg *best = NULL;
        int bl = 0;
        for (int q = 0; q < me->count; q++) {
            const Seg *sg = &me->seg[q];
            if (sg->y1 == sg->y2 && abs(sg->x2 - sg->x1) > bl) {
                bl = abs(sg->x2 - sg->x1);
                best = sg;
            }
        }
        if (best != NULL && bl >= wl + 2) {
            int sx = minInt(best->x1, best->x2) + (bl - wl) / 2;
            for (int k = 0; k < wl; k++) {
                put(sx + k, best->y1, w[k]);
            }
        } else {
            for (int q = 0; q < me->count; q++) {
                const Seg *sg = &me->seg[q];
                if (sg->x1 == sg->x2) {
                    int my = (sg->y1 + sg->y2) / 2;
                    for (int k = 0; k < wl; k++) {
                        put(sg->x1 + 2 + k, my, w[k]);
                    }
                    break;
                }
            }
        }
    }
    free(edges);

    /* ---- Buildings last, so their labels are never overwritten. */
    for (int i = 0; i < n; i++) {
        char open = '(', close = ')';
        if (isOnRoute(i, route, routeLen)) {
            open = '{';
            close = '}';
        }
        if (i == s) {
            open = '<';
            close = '>';
        }
        if (i == t) {
            open = '[';
            close = ']';
        }
        char text[LABEL_MAX + 1];
        labelText(i, open, close, text);
        for (int k = 0; text[k] != '\0'; k++) {
            put(pos[i].x + k, pos[i].y, text[k]);
        }
    }

    /* ---- Print it (without trailing spaces). */
    for (int y = 0; y < mapH; y++) {
        int last = MAP_W - 1;
        while (last >= 0 && grid[y][last] == ' ') {
            last--;
        }
        printf("  ");
        for (int x = 0; x <= last; x++) {
            putchar(grid[y][x]);
        }
        printf("\n");
    }
    printf("  <n> start   [n] destination   {n} on route   (n) other   ==# route   --| path\n");
}

void showMap(void) {
    drawMap(NULL, 0, -1, -1);
}

/* ---------- Dijkstra ---------- */

static void freeResult(Result *r) {
    if (r == NULL) {
        return;
    }
    free(r->dist);
    free(r->parent);
    free(r);
}

/* Shortest distances from building s. Stops early once t is settled.
   If verbose is true, prints every step. The caller must call freeResult(). */
static Result *dijkstra(int s, int t, bool verbose) {
    int n = names_used;

    Result *r = malloc(sizeof(Result));
    if (r == NULL) {
        printf("Out of memory.\n");
        return NULL;
    }
    r->dist = malloc(n * sizeof(int));
    r->parent = malloc(n * sizeof(int));
    r->work = 0;

    bool *done = calloc(n, sizeof(bool));   /* done[i] = distance of i is final */
    Heap *pq = createHeap(16);
    if (r->dist == NULL || r->parent == NULL || done == NULL || pq == NULL) {
        printf("Out of memory.\n");
        free(done);
        deleteHeap(pq);
        freeResult(r);
        return NULL;
    }

    for (int i = 0; i < n; i++) {
        r->dist[i] = INF;
        r->parent[i] = -1;
    }

    r->dist[s] = 0;
    heapPush(pq, 0, s);     /* (distance, building) */

    while (!heapEmpty(pq)) {
        Pair cur = heapPop(pq);
        int d = cur.first;
        int u = cur.second;

        if (done[u]) {
            continue;   /* old, longer entry for a building we already settled */
        }

        done[u] = true;
        r->work++;
        if (verbose) {
            printf("  Settle \"%s\" at %d m\n", names[u].name, d);
        }

        if (u == t) {
            break;
        }

        for (int i = 0; i < adj[u].size; i++) {
            int next = adj[u].connected[i].to;
            int newDist = d + adj[u].connected[i].w;

            if (!done[next] && newDist < r->dist[next]) {
                r->dist[next] = newDist;
                r->parent[next] = u;
                heapPush(pq, newDist, next);
                if (verbose) {
                    printf("      relax -> \"%s\" = %d m\n", names[next].name, newDist);
                }
            }
        }
    }

    free(done);
    deleteHeap(pq);
    return r;
}

void findShortestRoute(int s, int t) {
    if (s < 0 || s >= names_used || t < 0 || t >= names_used) {
        printf("Invalid building.\n");
        return;
    }
    if (s == t) {
        printf("You are already there (0 m).\n");
        return;
    }

    printf("\n--- Dijkstra steps ---\n");
    Result *r = dijkstra(s, t, true);
    if (r == NULL) {
        return;
    }
    printf("\n");

    int *path = malloc(names_used * sizeof(int));
    if (path == NULL) {
        printf("Out of memory.\n");
        freeResult(r);
        return;
    }

    bool reachable = (r->dist[t] != INF);
    int count = 0;
    if (reachable) {
        /* Follow parents from the destination back to the start, then reverse. */
        for (int v = t; v != -1; v = r->parent[v]) {
            path[count++] = v;
        }
        for (int i = 0, j = count - 1; i < j; i++, j--) {
            int temp = path[i];
            path[i] = path[j];
            path[j] = temp;
        }
    }

    drawMap(path, count, s, t);     /* count is 0 when there is no route */
    printf("\n");

    if (!reachable) {
        printf("UNREACHABLE: \"%s\" cannot be reached from \"%s\".\n", names[t].name, names[s].name);
        printf("Tip: add a path (option 3) that connects them.\n");
    } else {
        printf("ROUTE: %s -> %s\n", names[s].name, names[t].name);
        int total = 0;
        for (int i = 0; i < count; i++) {
            printf("  %2d. %-20s", i + 1, names[path[i]].name);
            if (i > 0) {
                int w = edgeWeight(path[i - 1], path[i]);
                total += w;
                printf("  +%3d m  (total %3d m)", w, total);
            }
            printf("\n");
        }
        printf("TOTAL: %d m | %d hops | %lld buildings settled\n", r->dist[t], count - 1, r->work);
    }

    free(path);
    freeResult(r);
}
