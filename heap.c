#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "heap.h"

void swap(Pair **a, Pair **b) {
    Pair *temp = *a;
    *a = *b;
    *b = temp;
}

int compare(Pair *a, Pair *b) {
    if (a->first == b->first) {
        if (a->second == b->second) {
            return 0;
        }

        if (a->second < b->second) {
            return -1;
        }

        return 1;
    }

    if (a->first < b->first) {
        return -1;
    }

    return 1;
}

void push(Heap *heap, Pair *value) {
    if (heap == NULL) {
        printf("Heap can't be NULL\n");
        return -1;
    }
    if (heap->size == heap->capacity) {
        printf("Heap is full\n");
        return;
    }

    int i = heap->size++;
    heap->arr[i] = value;

    while (i > 0) {
        int parent = (i - 1) / 2;

        if (heap->cmp(heap->arr[parent], heap->arr[i]) <= 0) {
            break;
        }

        swap(&heap->arr[parent], &heap->arr[i]);
        i = parent;
    }
}

void push2(Heap *heap, int first, int second) {
    Pair *pair = malloc(sizeof(Pair));
    pair->first = first;
    pair->second = second;

    push(heap, pair);
}

Pair* top(Heap *heap) {
    if (heap == NULL) {
        printf("Heap can't be NULL\n");
        return NULL;
    }
    if (heap->size == 0) {
        printf("Heap is empty\n");
        return NULL;
    }

    return heap->arr[0];
}

void pop(Heap *heap) {
    if (heap == NULL) {
        printf("Heap can't be NULL\n");
        return;
    }

    if (heap->size == 0) {
        printf("Heap is empty\n");
        return;
    }

    heap->arr[0] = heap->arr[--heap->size];

    int i = 0;

    while (1) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int smallest = i;

        if (left < heap->size && heap->cmp(heap->arr[left], heap->arr[smallest]) < 0)
            smallest = left;

        if (right < heap->size && heap->cmp(heap->arr[right], heap->arr[smallest]) < 0)
            smallest = right;

        if (smallest == i)
            break;

        swap(&heap->arr[i], &heap->arr[smallest]);
        i = smallest;
    }
}

bool empty(Heap *heap) {
    if (heap == NULL) {
        printf("Heap can't be NULL\n");
        return;
    }

    return heap->size == 0;
}

Heap* createHeap(int capacity) {
    if (capacity == 0) {
        printf("Failed to create Heap of 0 capacity\n");
        return NULL;
    }

    Heap *heap = malloc(sizeof(Heap));
    if (heap == NULL) {
        printf("Failed to create Heap\n");
        return NULL;
    }

    heap->size = 0;
    heap->capacity = capacity;
    heap->push = push;
    heap->push2 = push2;
    heap->pop = pop;
    heap->top = top;
    heap->arr = malloc(capacity * sizeof(int));
    heap->cmp = compare;
    return heap;
}

void deleteHeap(Heap *heap) {
    if (heap == NULL) {
        return;
    }

    for (int i=0; i<heap->size; i++) {
        free(heap->arr[i]);
    }
    free(heap->arr);
    free(heap);
}