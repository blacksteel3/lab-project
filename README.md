# Campus Navigator

A terminal program that finds the shortest walking route between campus buildings
using **Dijkstra's algorithm**. It draws the campus as an ASCII map, prints every
step Dijkstra takes, and shows the final route with distances.

The project was first written in C++ (`source.cpp`, kept for reference) and has
been rewritten in plain C.

---

## Files

| File | What it contains |
|------|------------------|
| `main.c`  | Sample campus data, the menu, and reading user input |
| `graph.h` / `graph.c` | The campus graph: buildings, paths, the ASCII map, and Dijkstra |
| `heap.h` / `heap.c`   | A min-heap (priority queue) used by Dijkstra |
| `source.cpp` | The original C++ version (not part of the C build) |

---

## How to run

All three `.c` files must be compiled **together**, because `main.c` uses functions
from `graph.c`, and `graph.c` uses functions from `heap.c`.

### From a terminal (Linux / macOS / Windows with MinGW)

```
gcc -Wall -o campus main.c graph.c heap.c
./campus          (Linux / macOS)
campus.exe        (Windows)
```

### In VS Code with the "C/C++ Compile Run" extension

By default the extension compiles only the open file (`main.c`), so the build fails
with errors like `undefined reference to 'initGraph'`. Either:

- run the `gcc` command above in VS Code's terminal (Ctrl+`), **or**
- open Settings (Ctrl+,), search for `c-cpp-compile-run c-flags`, and set it to
  `-Wall graph.c heap.c` so the other two files are compiled as well.

---

## Using the program

When the program starts, it loads a sample campus of 12 buildings and prints the map.
The *Annex (Closed)* has no paths on purpose, to show what happens when a building
cannot be reached.

```
 1  List buildings & paths
 2  Add building
 3  Add path
 4  Find shortest route
 5  Show campus map
 6  Reload sample campus
 0  Exit
```

You can name a building by its name (letter case does not matter, e.g. `main gate`)
or by its number in the list (e.g. `1`).

### Reading the map

| Symbol | Meaning |
|--------|---------|
| `(n)Name` | a normal building, `n` is its number |
| `<n>Name` | start of the route |
| `[n]Name` | destination |
| `{n}Name` | a building the route passes through |
| `-` `\|` `+` | a walking path (`+` where lines cross) |
| `=` `#` | the shortest route, with each path's length written on it (e.g. `300m`) |

---

## Program flow

```
main()
 |
 |-- loadData()            initGraph(50), then addNode() for each sample building
 |                         and addEdge() for each sample path
 |-- showMap()             print the starting map
 |
 +-- loop:
      showMenu()
      readInt("Choice")
      |
      |-- 1  listNodes()
      |-- 2  doAddBuilding()  -> readLine() -> addNode(name, -1, -1)
      |-- 3  doAddPath()      -> readLine() x2 -> findNode() x2 -> readInt() -> addEdge()
      |-- 4  doShortest()     -> readLine() x2 -> findNode() x2 -> findShortestRoute()
      |                              |
      |                              |-- dijkstra()   prints each "Settle" / "relax" step
      |                              |-- rebuild the route from the parent[] array
      |                              |-- drawMap()    map with the route highlighted
      |                              +-- print route table, or UNREACHABLE
      |-- 5  showMap()
      |-- 6  loadData()       start the sample campus again
      +-- 0  freeGraph(), print "Goodbye!", exit
```

### How Dijkstra works here

1. Set every building's distance to infinity (`INT_MAX`), and the start's distance to 0.
   Push `(0, start)` onto the min-heap.
2. Pop the entry with the smallest distance. If that building is already *settled*
   (its distance is final), skip it. Otherwise mark it settled.
3. If it is the destination, stop early.
4. For each neighbour that is not settled yet: if going through the current building
   gives a shorter distance, update `dist[]` and `parent[]` and push the new
   distance onto the heap ("relax").
5. Repeat until the heap is empty.
6. Follow `parent[]` back from the destination to the start, then reverse the list
   to get the route. If the destination's distance is still infinity, it is unreachable.

Time complexity: **O((V + E) log V)**, where V = number of buildings and E = number of paths.

---

## Functions

### main.c

| Function | What it does |
|----------|--------------|
| `main()` | Loads the sample campus, shows the map, then runs the menu loop until the user enters 0. |
| `loadData()` | Clears the campus with `initGraph(MAX_BUILDINGS)` and adds the sample buildings (`locations[]`) and paths (`paths[]`). |
| `readLine(prompt, buf, size)` | Prints a prompt and reads one line of input without the newline. If the line is too long, the rest is thrown away. Returns false at end of input. |
| `readInt(prompt)` | Keeps asking until the user types a whole number. Exits the program cleanly at end of input. |
| `isBlank(s)` | True if the text contains only spaces. |
| `showMenu()` | Prints the menu. |
| `doAddBuilding()` | Asks for a name and adds the building at a free spot on the map. |
| `doAddPath()` | Asks for two buildings and a distance (at most 1,000,000 m), then adds the path. |
| `doShortest()` | Asks for start and destination, then calls `findShortestRoute()`. |

### graph.c: public functions (declared in graph.h)

| Function | What it does |
|----------|--------------|
| `initGraph(maxNodes)` | Frees any old campus and makes room for up to `maxNodes` buildings. |
| `freeGraph()` | Frees all memory used by the campus. |
| `addNode(name, x, y)` | Adds a building at map column `x`, row `y` (pass `-1, -1` to place it automatically). Rejects empty names, names made only of digits, duplicates, and adding to a full campus. |
| `addEdge(u, v, w)` | Adds a two-way path of `w` metres between buildings `u` and `v`. If the path already exists, keeps the shorter distance. |
| `findNode(text)` | Finds a building by name (any letter case) or by list number. Returns its index, or -1 if not found. |
| `nodeCount()` | Number of buildings. |
| `listNodes()` | Prints every building and its paths. |
| `showMap()` | Prints the plain ASCII map. |
| `findShortestRoute(s, t)` | Runs Dijkstra from `s` to `t`, prints the steps, the map with the route, and the route table (or an UNREACHABLE message). |

### graph.c: internal helpers (`static`)

| Function | What it does |
|----------|--------------|
| `minInt`, `maxInt` | Smaller / larger of two ints. |
| `trimCopy` | Copies a string without leading and trailing spaces. |
| `sameName` | Compares two names, ignoring letter case. |
| `isNumber` | True if the text contains only digits. |
| `edgeWeight(u, v)` | Length of the path u–v, or -1 if there is no path. |
| `autoPlace` | Finds a free spot on the map for a new building. |
| `dijkstra(s, t, verbose)` | The algorithm itself. Returns `dist[]`, `parent[]`, and the number of buildings settled. |
| `freeResult` | Frees what `dijkstra()` returned. |
| `drawMap(route, len, s, t)` | Builds the map in a character grid and prints it. |
| `labelText`, `labelLen` | Build a building's label, such as `(3)Library`, with the brackets that show its role. |
| `put` | Writes one character into the grid, if it is inside the map. |
| `vFree`, `markV` | Check / mark columns that already have vertical lines, so lines don't overlap. |
| `addSeg`, `drawSeg` | Store / draw one straight piece of a path. |
| `compareEdges` | Sort order for paths, so the map always looks the same. |
| `isRouteEdge`, `isOnRoute` | Check whether a path or a building is part of the route. |

### heap.c: min-heap of `(distance, building)` pairs

| Function | What it does |
|----------|--------------|
| `createHeap(capacity)` | Makes an empty heap. |
| `deleteHeap(heap)` | Frees the heap. |
| `heapEmpty(heap)` | True if there is nothing in the heap. |
| `heapPush(heap, dist, node)` | Adds an entry and moves it up to its place. Doubles the storage when full. |
| `heapPop(heap)` | Removes and returns the entry with the smallest distance. |
| `swap`, `isSmaller` | Internal helpers (ties are broken by the smaller building index). |
