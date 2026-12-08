#include <stdio.h>
#include <stdlib.h>
#include "heap.h"

/* Swap two entries. */
static void swap(Pair *a, Pair *b) {
    Pair temp = *a;
    *a = *b;
    *b = temp;
}

/* Returns true if a should come out of the heap before b. */
static bool isSmaller(Pair a, Pair b) {
    if (a.first != b.first) {
        return a.first < b.first;
    }
    return a.second < b.second;
}

Heap *createHeap(int capacity) {
    if (capacity <= 0) {
        capacity = 16;
    }

    Heap *heap = malloc(sizeof(Heap));
    if (heap == NULL) {
        printf("Failed to create heap.\n");
        return NULL;
    }

    heap->arr = malloc(capacity * sizeof(Pair));
    if (heap->arr == NULL) {
        printf("Failed to create heap.\n");
        free(heap);
        return NULL;
    }

    heap->size = 0;
    heap->capacity = capacity;
    return heap;
}

void deleteHeap(Heap *heap) {
    if (heap == NULL) {
        return;
    }
    free(heap->arr);
    free(heap);
}

bool heapEmpty(const Heap *heap) {
    return heap == NULL || heap->size == 0;
}

bool heapPush(Heap *heap, int first, int second) {
    if (heap == NULL) {
        return false;
    }

    /* Full? Double the storage, so the heap never overflows. */
    if (heap->size == heap->capacity) {
        int newCapacity = heap->capacity * 2;
        Pair *bigger = realloc(heap->arr, newCapacity * sizeof(Pair));
        if (bigger == NULL) {
            printf("Out of memory.\n");
            return false;
        }
        heap->arr = bigger;
        heap->capacity = newCapacity;
    }

    /* Put the new entry at the end, then move it up while it is smaller than its parent. */
    int i = heap->size++;
    heap->arr[i].first = first;
    heap->arr[i].second = second;

    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!isSmaller(heap->arr[i], heap->arr[parent])) {
            break;
        }
        swap(&heap->arr[i], &heap->arr[parent]);
        i = parent;
    }
    return true;
}

Pair heapPop(Heap *heap) {
    Pair empty = {-1, -1};
    if (heapEmpty(heap)) {
        return empty;   /* caller should check heapEmpty() first */
    }

    Pair smallest = heap->arr[0];

    /* Move the last entry to the top, then push it down to its place. */
    heap->arr[0] = heap->arr[--heap->size];

    int i = 0;
    while (1) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int best = i;

        if (left < heap->size && isSmaller(heap->arr[left], heap->arr[best])) {
            best = left;
        }
        if (right < heap->size && isSmaller(heap->arr[right], heap->arr[best])) {
            best = right;
        }
        if (best == i) {
            break;
        }
        swap(&heap->arr[i], &heap->arr[best]);
        i = best;
    }
    return smallest;
}