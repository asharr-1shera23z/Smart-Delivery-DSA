// Vehicle.h - Aleena (Module C)
// This file stores vehicle information and its current state.
#pragma once
#include "RouteList.h"
struct Vehicle {
    string id;
    int capacity = 0, load = 0;
    int currentNode = DEPOT, status = AT_DEPOT;
    RouteList route;
    PathQueue path;
    int nextNode = -1, arriveAt = 0, legCost = 0;
    int serviceUntil = 0, firstLoadTime = -1;
    bool returningHome = false;
    //Check if the vehicle has any urgent package.
    int freeSpace() const {
        return capacity - load;
    }

    //Check if package can be loaded at the depot without exceeding capacity.
    bool canLoad(int weight) const {
        return status == AT_DEPOT && load + weight <= capacity;
    }

    //Check if the vehicle has any urgent package.
    bool hasUrgent() const {
        for (Stop* s = route.first(); s; s = s->next)
            if (s->pkg->priority == URGENT) return true;
        return false;
    }
};