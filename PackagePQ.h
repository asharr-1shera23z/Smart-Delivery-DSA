// PackagePQ.h - Rubina (Module B): max-heap of pending packages.
// Highest key at the root (index 1). Each package remembers its
// heapIndex, so PRIORITY / CANCEL fix it in O(log P), no searching.
#pragma once
#include "Types.h"
class PackagePQ {
    Package* a[MAX_PACKAGES + 1]; int count = 0;   // a[0] is unused
    bool higher(Package* x, Package* y) const {    // x served before y?
        if (x->key != y->key) return x->key > y->key;
        if (x->deadline != y->deadline) return x->deadline < y->deadline;
        return idNumber(x->id) < idNumber(y->id);
    }
    void swapItems(int i, int j) {
        Package* t = a[i]; a[i] = a[j]; a[j] = t;
        a[i]->heapIndex = i; a[j]->heapIndex = j;
    }
    void heapifyUp(int i) {
        while (i > 1 && higher(a[i], a[i / 2])) { swapItems(i, i / 2); i = i / 2; }
    }
    void heapifyDown(int i) {
        while (true) {
            int left = 2 * i, right = left + 1, best = i;
            if (left <= count && higher(a[left], a[best])) best = left;
            if (right <= count && higher(a[right], a[best])) best = right;
            if (best == i) break;
            swapItems(i, best); i = best;
        }
    }
public:
    bool isEmpty() const { return count == 0; }
    int size() const { return count; }
    Package* peek() const { return count ? a[1] : NULL; }
    Package* at(int i) const { return i >= 1 && i <= count ? a[i] : NULL; }
    void insert(Package* p) {
        if (count >= MAX_PACKAGES) return;
        a[++count] = p; p->heapIndex = count;
        heapifyUp(count);
    }
    void removeAt(int i) {
        if (i < 1 || i > count) return;
        swapItems(i, count);
        a[count]->heapIndex = -1; count--;
        if (i <= count) { heapifyUp(i); heapifyDown(i); }
    }
    Package* extractMax() { Package* top = peek(); if (top) removeAt(1); return top; }
    void updateKey(Package* p) {                   // after p->key changed
        if (p->heapIndex >= 1 && p->heapIndex <= count) {
            heapifyUp(p->heapIndex); heapifyDown(p->heapIndex);
        }
    }
    void buildHeap() { for (int i = count / 2; i >= 1; i--) heapifyDown(i); }
};
