// RouteList.h - Aleena (Module C): a vehicle's stops as a singly
// linked list, plus PathQueue, the queue of road nodes still to drive.
// RouteList = which packages, in which order. PathQueue = which roads.

//is mein 2 datastructures use ho rhy hai(routelist->singly linked list, pathqueue->array basedqueue)
#pragma once
#include "Types.h"
//(SINGLY LINKED LIST)
struct Stop {
    Package* pkg; 
    int plannedArrival = -1; 
    Stop* next = NULL;
    //constructor
    Stop(Package* p) : pkg(p) {
    }
};
class RouteList {
    Stop* head = NULL; 
    Stop* tail = NULL; 
    int k = 0;
public:
    //destructor
    ~RouteList() { 
        clear(); 
    }
    bool isEmpty() const { 
        return k == 0; 
    }
    int size() const { 
        return k; 
    }
    Stop* first() const { 
        return head; 
    }
    void insertEnd(Package* p) {                   // O(1) with the tail
        Stop* s = new Stop(p);
        if (tail) 
            tail->next = s; 
        else 
            head = s;
            tail = s; 
            k++;
    }
    Package* removeFirst() {
        if (!head) 
        return NULL;
        Stop* s = head; 
        head = head->next;
        if (!head) tail = NULL;
        Package* p = s->pkg; 
        delete s; 
        k--;
        return p;
    }
    bool removePackage(const string& id) {         // search, then relink
        Stop* cur = head; 
        Stop* prev = NULL;
        while (cur && cur->pkg->id != id) { 
            prev = cur; 
            cur = cur->next; 
        }
        if (!cur) 
            return false;
        if (prev) 
            prev->next = cur->next; 
        else 
            head = cur->next;
        if (tail == cur) 
            tail = prev;
        delete cur; 
        k--;
        return true;
    }
    bool contains(const string& id) const {
        for (Stop* s = head; s; s = s->next)
            if (s->pkg->id == id) 
                return true;
        return false;
    }
    int totalWeight() const {
        int sum = 0;
        for (Stop* s = head; s; s = s->next) 
            sum += s->pkg->weight;
        return sum;
    }
    int moveToArray(Package* out[]) {              // copy out and empty
        int m = 0;
        while (!isEmpty()) 
            out[m++] = removeFirst();
        return m;
    }
    void clear() { 
        while (!isEmpty())
            removeFirst(); }
};
//pathqueue (Arraybased queue)
class PathQueue {
    int a[MAX_NODES]; 
    int frontIdx = 0; 
    int count = 0;
public:
    bool isEmpty() const {
         return count == 0; 
        }
    int size() const { 
        return count; 
    }
    void clear() { 
        frontIdx = 0; 
        count = 0; 
    }
    void enqueue(int x) {
        if (frontIdx + count >= MAX_NODES) {       // shift back to start
            for (int i = 0; i < count; i++) 
                a[i] = a[frontIdx + i];
            frontIdx = 0;
        }
        if (count < MAX_NODES) 
            a[frontIdx + count++] = x;
    }
    int dequeue() { 
        return count ? (count--, a[frontIdx++]) : -1; 
    }
    int at(int i) const { 
        return a[frontIdx + i]; }
};
