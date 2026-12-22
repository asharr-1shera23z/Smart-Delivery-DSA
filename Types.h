// Types.h - GENERAL file (shared by all, lead: Ashar)
// Common data and constants. One depot (node 0), time in minutes, kg.
#pragma once
#include <iostream>
#include <string>
using namespace std;
const int DEPOT = 0, INF = 1000000000;   // INF means "no open road"
const int SERVICE_TIME = 2;              // minutes spent at each stop
const int MAX_HOLD = 30;                 // max wait at depot to fill up
const int FILL_PERCENT = 80;             // proposed leaves at 80% full
const int TIGHT_SLACK = 20, SWAP_SLACK = 60;
const int W_PRIORITY = 100, W_WAIT = 2;  // score weights (Dispatcher.h)
const int MAX_NODES = 100, MAX_VEHICLES = 50;
const int MAX_PACKAGES = 2000, MAX_EVENTS = 5000;
enum Priority { NORMAL = 1, HIGH = 2, URGENT = 3 };
enum PkgStatus { PENDING, ASSIGNED, IN_TRANSIT, DELIVERED, CANCELLED, UNREACHABLE };
enum VehStatus { AT_DEPOT, EN_ROUTE, RETURNING, DOWN };
struct Package {
    string id, vehicleId, reason;        // vehicleId is "" when not loaded
    int dest = 0, weight = 0, priority = NORMAL;
    int deadline = 0, arrival = 0, status = PENDING;
    long long key = 0;                   // priority score for the max-heap
    int heapIndex = -1;                  // position in heap, -1 if outside
    int deliveredAt = -1;
};
struct Edge {                            // one road in the adjacency list
    int to, cost; bool blocked = false; Edge* next = NULL;
    Edge(int t, int c) : to(t), cost(c) {}
};
struct Event {                           // one timed change, e.g. 5 BLOCK 2 3
    int time = 0, x = 0, y = 0, z = 0, w = 0;  // numbers, see Loader.h
    string type, a;                      // type, plus package/vehicle id
};
inline string statusName(int s) {
    const char* names[] = {"PENDING", "ASSIGNED", "IN_TRANSIT",
                           "DELIVERED", "CANCELLED", "UNREACHABLE"};
    return names[s];
}
// Numeric part of an id, so P9 comes before P10 in ties.
inline int idNumber(const string& id) {
    int n = 0;
    for (int i = 0; i < (int)id.size(); i++)
        if (id[i] >= '0' && id[i] <= '9') n = n * 10 + (id[i] - '0');
    return n;
}
