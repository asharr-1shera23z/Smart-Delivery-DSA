
#pragma once
#include <iostream>
#include <string>
using namespace std;

// Common constants
const int DEPOT = 0;
const int INF = 1000000000;

const int SERVICE_TIME = 2;
const int MAX_HOLD = 30;
const int FILL_PERCENT = 80;

const int TIGHT_SLACK = 20;
const int SWAP_SLACK = 60;

const int W_PRIORITY = 100;
const int W_WAIT = 2;

const int MAX_NODES = 100;
const int MAX_VEHICLES = 50;
const int MAX_PACKAGES = 2000;
const int MAX_EVENTS = 5000;


enum Priority {
    NORMAL = 1,
    HIGH = 2,
    URGENT = 3
};

enum PkgStatus {
    PENDING,
    ASSIGNED,
    IN_TRANSIT,
    DELIVERED,
    CANCELLED,
    UNREACHABLE
};

enum VehStatus {
    AT_DEPOT,
    EN_ROUTE,
    RETURNING,
    DOWN
};


// Package information
struct Package {
    string id;
    string vehicleId;
    string reason;

    int dest = 0;
    int weight = 0;
    int priority = NORMAL;
    int deadline = 0;
    int arrival = 0;
    int status = PENDING;

    long long key = 0;
    int heapIndex = -1;
    int deliveredAt = -1;
};


// Road connection
struct Edge {
    int to;
    int cost;
    bool blocked = false;
    Edge* next = NULL;

    Edge(int node, int roadCost) {
        to = node;
        cost = roadCost;
    }
};


// Simulation event
struct Event {
    int time = 0;
    int x = 0;
    int y = 0;
    int z = 0;
    int w = 0;

    string type;
    string a;
};


inline string statusName(int status) {
    const char* names[] = {
        "PENDING", "ASSIGNED", "IN_TRANSIT",
        "DELIVERED", "CANCELLED", "UNREACHABLE"
    };

    return names[status];
}


// Extract number from package or vehicle ID
inline int idNumber(const string& id) {
    int num = 0;

    for (int i = 0; i < (int)id.size(); i++) {
        char ch = id[i];

        if (ch >= '0' && ch <= '9') {
            num = num * 10 + (ch - '0');
        }
    }

    return num;
}
