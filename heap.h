typedef struct {
    int first;
    int second;
} Pair;

struct Heap {
    Pair **arr;
    int size;
    int capacity;

    Pair* (*top)(Heap *);
    void (*push)(Heap *, int);
    void (*push2)(Heap *heap, int first, int second);
    void (*pop)(Heap *);
    int (*cmp)(Pair *, Pair *);
    bool (*empty)(Heap *);
};

typedef struct Heap Heap;
Heap* createHeap(int capacity);
void deleteHeap(Heap *heap);