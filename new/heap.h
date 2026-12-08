#ifndef HEAP_H
#define HEAP_H

#include <stdbool.h>

/* One heap entry: first = distance (the priority), second = building index. */
typedef struct {
    int first;
    int second;
} Pair;

/* Min-heap: the entry with the smallest distance is always at arr[0]. */
typedef struct {
    Pair *arr;
    int size;
    int capacity;
} Heap;

Heap *createHeap(int capacity);
void deleteHeap(Heap *heap);
bool heapEmpty(const Heap *heap);
bool heapPush(Heap *heap, int first, int second);
Pair heapPop(Heap *heap);   /* removes and returns the smallest entry */

#endif