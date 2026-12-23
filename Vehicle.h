// Vehicle.h - Aleena (Module C): one delivery vehicle and its state.
#pragma once
#include "RouteList.h"
struct Vehicle {
    string id;
    int capacity = 0, load = 0;          // kg; load = sum of route weights
    int currentNode = DEPOT, status = AT_DEPOT;
    RouteList route;                     // stops still to deliver, in order
    PathQueue path;                      // road nodes still to drive
    int nextNode = -1, arriveAt = 0, legCost = 0;  // road being driven now
    int serviceUntil = 0, firstLoadTime = -1;
    bool returningHome = false;          // undeliverable cargo going back
    int freeSpace() const { 
        return capacity - load; 
    }
    // Hard rules H1 + H2: load only at the depot, never over capacity.
    bool canLoad(int weight) const { 
        return status == AT_DEPOT && load + weight <= capacity; 
    }
    bool hasUrgent() const {
        for (Stop* s = route.first(); s; s = s->next)
            if (s->pkg->priority == URGENT) return true;
        return false;
    }
};
