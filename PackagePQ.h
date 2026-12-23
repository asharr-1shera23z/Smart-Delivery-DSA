// PackagePQ.h - Rubina (Module B): max-heap of pending packages.
// 1-based indexing: root is at index 1 (index 0 is unused).
// Each package stores its heapIndex for O(log P) updates and removal.
#pragma once
#include "Types.h"

class PackagePQ {
private:
    Package* a[MAX_PACKAGES + 1];
    int count = 0;

    int parent(int i) const { return i / 2; }
    int leftChild(int i) const { return 2 * i; }
    int rightChild(int i) const { return 2 * i + 1; }

    // Returns true if package x has higher priority than package y
    bool higher(Package* x, Package* y) const {
        if (x->key != y->key) {
            return x->key > y->key;
        }
        if (x->deadline != y->deadline) {
            return x->deadline < y->deadline;
        }
        return idNumber(x->id) < idNumber(y->id);
    }

    void swapItems(int i, int j) {
        Package* temp = a[i];
        a[i] = a[j];
        a[j] = temp;
        a[i]->heapIndex = i;
        a[j]->heapIndex = j;
    }

    void heapifyUp(int i) {
        while (i > 1 && higher(a[i], a[parent(i)])) {
            swapItems(i, parent(i));
            i = parent(i);
        }
    }

    void heapifyDown(int i) {
        while (true) {
            int l = leftChild(i);
            int r = rightChild(i);
            int maxIndex = i;

            if (l <= count && higher(a[l], a[maxIndex])) {
                maxIndex = l;
            }
            if (r <= count && higher(a[r], a[maxIndex])) {
                maxIndex = r;
            }
            if (maxIndex == i) {
                break;
            }
            swapItems(i, maxIndex);
            i = maxIndex;
        }
    }

public:
    bool isEmpty() const {
        return count == 0;
    }

    int size() const {
        return count;
    }

    Package* peek() const {
        if (count == 0) {
            return NULL;
        }
        return a[1];
    }

    Package* at(int i) const {
        if (i < 1 || i > count) {
            return NULL;
        }
        return a[i];
    }

    void insert(Package* p) {
        if (count >= MAX_PACKAGES) {
            return;
        }
        count++;
        a[count] = p;
        p->heapIndex = count;
        heapifyUp(count);
    }

    void removeAt(int i) {
        if (i < 1 || i > count) {
            return;
        }
        swapItems(i, count);
        a[count]->heapIndex = -1;
        count--;
        if (i <= count) {
            heapifyUp(i);
            heapifyDown(i);
        }
    }

    Package* extractMax() {
        Package* top = peek();
        if (top != NULL) {
            removeAt(1);
        }
        return top;
    }

    void updateKey(Package* p) {
        if (p->heapIndex >= 1 && p->heapIndex <= count) {
            heapifyUp(p->heapIndex);
            heapifyDown(p->heapIndex);
        }
    }

    void buildHeap() {
        for (int i = count / 2; i >= 1; i--) {
            heapifyDown(i);
        }
    }
};
