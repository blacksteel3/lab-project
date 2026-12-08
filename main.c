/* Campus Navigator - shortest walking route between campus buildings (Dijkstra).
   Build: gcc -std=c99 -Wall -o campus main.c graph.c heap.c */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include "graph.h"

#define MAX_BUILDINGS 50        /* sample buildings + room for the user's own */
#define MAX_DISTANCE 1000000    /* keeps route totals far away from int overflow */
#define LINE_LEN 256

/* ---------- sample campus ---------- */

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
    {"Annex (Closed)", 80, 0}   /* no paths on purpose: shows an unreachable building */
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

/* Start a fresh campus and fill it with the sample data. */
bool loadData(void) {
    if (!initGraph(MAX_BUILDINGS)) {
        return false;
    }

    int n = sizeof(locations) / sizeof(locations[0]);
    for (int i = 0; i < n; i++) {
        addNode(locations[i].name, locations[i].x, locations[i].y);
    }

    n = sizeof(paths) / sizeof(paths[0]);
    for (int i = 0; i < n; i++) {
        addEdge(paths[i].u, paths[i].v, paths[i].w);
    }
    return true;
}

/* ---------- reading input ---------- */

/* Read one line into buf (without the newline). Returns false at end of input. */
bool readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buf, size, stdin) == NULL) {
        return false;
    }

    int len = (int)strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        /* Line was longer than buf: throw the rest of it away. */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    return true;
}

/* Read a whole number. Keeps asking until the input is valid. Ends the program at end of input. */
int readInt(const char *prompt) {
    char buf[LINE_LEN];
    while (1) {
        if (!readLine(prompt, buf, LINE_LEN)) {
            printf("\nGoodbye!\n");
            freeGraph();
            exit(0);
        }

        char *end;
        errno = 0;
        long v = strtol(buf, &end, 10);
        while (*end == ' ' || *end == '\t' || *end == '\r') {
            end++;
        }

        if (end != buf && *end == '\0' && errno == 0 && v >= INT_MIN && v <= INT_MAX) {
            return (int)v;
        }
        printf("  Please enter a whole number.\n");
    }
}

/* True if the text has only spaces in it. */
bool isBlank(const char *s) {
    for (; *s != '\0'; s++) {
        if (*s != ' ' && *s != '\t' && *s != '\r') {
            return false;
        }
    }
    return true;
}

/* ---------- menu actions ---------- */

void showMenu(void) {
    printf("\n");
    printf("==================================================\n");
    printf(" CAMPUS NAVIGATOR - shortest walk between buildings\n");
    printf("==================================================\n");
    printf(" 1  List buildings & paths\n");
    printf(" 2  Add building\n");
    printf(" 3  Add path\n");
    printf(" 4  Find shortest route\n");
    printf(" 5  Show campus map\n");
    printf(" 6  Reload sample campus\n");
    printf(" 0  Exit\n");
    printf("==================================================\n");
}

void doAddBuilding(void) {
    char name[LINE_LEN];
    if (!readLine("  Building name: ", name, LINE_LEN)) {
        return;
    }
    if (addNode(name, -1, -1)) {
        printf("  Added as building %d. Connect it with option 3.\n", nodeCount());
    }
}

void doAddPath(void) {
    char a[LINE_LEN], b[LINE_LEN];
    if (!readLine("  Building 1 (name or number): ", a, LINE_LEN) ||
        !readLine("  Building 2 (name or number): ", b, LINE_LEN)) {
        return;
    }

    int u = findNode(a);
    int v = findNode(b);
    if (u == -1 || v == -1) {
        printf("  Building not found: \"%s\". Use option 1 to see the list.\n", u == -1 ? a : b);
        return;
    }

    int w = readInt("  Distance (m): ");
    if (w > MAX_DISTANCE) {
        printf("  Distance is too large (max %d m).\n", MAX_DISTANCE);
        return;
    }
    if (addEdge(u, v, w)) {
        printf("  Path saved.\n");
    }
}

void doShortest(void) {
    if (nodeCount() == 0) {
        printf("  Campus is empty. Reload the sample (6) or add buildings (2).\n");
        return;
    }

    char a[LINE_LEN], b[LINE_LEN];
    if (!readLine("  From (name or number): ", a, LINE_LEN) ||
        !readLine("  To   (name or number): ", b, LINE_LEN)) {
        return;
    }
    if (isBlank(a) || isBlank(b)) {
        printf("  Empty input. Enter a building name or its number.\n");
        return;
    }

    int s = findNode(a);
    int t = findNode(b);
    if (s == -1 || t == -1) {
        printf("  Building not found: \"%s\". Use option 1 to see the list.\n", s == -1 ? a : b);
        return;
    }

    findShortestRoute(s, t);
}

/* ---------- main ---------- */

int main(void) {
    if (!loadData()) {
        return 1;
    }

    printf("Sample campus loaded: %d buildings.\n", nodeCount());
    printf("The Annex is disconnected on purpose (unreachable demo).\n\n");
    showMap();

    while (1) {
        showMenu();
        int choice = readInt("  Choice > ");
        printf("\n");

        if (choice == 0) {
            break;
        } else if (choice == 1) {
            listNodes();
        } else if (choice == 2) {
            doAddBuilding();
        } else if (choice == 3) {
            doAddPath();
        } else if (choice == 4) {
            doShortest();
        } else if (choice == 5) {
            showMap();
        } else if (choice == 6) {
            if (loadData()) {
                printf("  Sample campus reloaded.\n");
            }
        } else {
            printf("  Invalid option. Choose a number from the menu.\n");
        }
    }

    freeGraph();
    printf("Goodbye!\n");
    return 0;
}
