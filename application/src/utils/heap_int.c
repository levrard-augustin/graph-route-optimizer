/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN and Matthieu LE BERRE.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#include "heap_int.h"

HeapInt* HeapInt_create(int capacity)
{
    HeapInt* heap = (HeapInt*)calloc(1, sizeof(HeapInt));
    heap->pairs = (HeapIntPair*)calloc(capacity, sizeof(HeapIntPair));
    AssertNew(heap);
    AssertNew(heap->pairs);
    heap->size = 0;
    heap->capacity = capacity;
    return heap;
}

void HeapInt_destroy(HeapInt* heap)
{
    if (heap == NULL)return;
    free(heap->pairs);
    free(heap);
}

void HeapInt_insert(HeapInt* heap, int value, int priority)
{
    if (heap->size >= heap->capacity)
    {
        heap->capacity *= 2;
        heap->pairs = (HeapIntPair*)realloc(heap->pairs, heap->capacity * sizeof(HeapIntPair));
        AssertNew(heap->pairs);
    }
    heap->pairs[heap->size].value = value;
    heap->pairs[heap->size].priority = priority;
    heap->size++;
    int i = heap->size - 1;
    while (i > 0)
    {
        int daron = (i - 1) / 2;
        if (heap->pairs[i].priority < heap->pairs[daron].priority)
        {
            HeapIntPair tmp = heap->pairs[daron];
            heap->pairs[daron] = heap->pairs[i];
            heap->pairs[i] = tmp;
            i = daron;
        }
        else break;
    }
}

HeapIntPair HeapInt_min(HeapInt* heap)
{
    HeapIntPair min = heap->pairs[0];
    heap->size--;
    heap->pairs[0] = heap->pairs[heap->size];
    int i = 0;
    while (true)
    {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int small = i;
        if (left < heap->size && heap->pairs[left].priority < heap->pairs[small].priority)
        {
            small = left;
        }
        if (right < heap->size && heap->pairs[right].priority < heap->pairs[small].priority)
        {
            small = right;
        }
        if (small == i) break;
        HeapIntPair tmp = heap->pairs[i];
        heap->pairs[i] = heap->pairs[small];
        heap->pairs[small] = tmp;
        i = small;
    }
    return min;
}
