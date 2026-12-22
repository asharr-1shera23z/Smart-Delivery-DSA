// Graph.h - Ashar (Module A): road network as an adjacency list.
// Each undirected road is stored twice: u -> v and v -> u.
#pragma once
#include "Types.h"
class Graph {
    int n = 0;
    Edge* adj[MAX_NODES];                // adj[u] = roads starting at u
public:
    Graph() { for (int i = 0; i < MAX_NODES; i++) adj[i] = NULL; }
    void init(int nodes) {
        n = nodes;
        for (int i = 0; i < MAX_NODES; i++) adj[i] = NULL;
    }
    int size() const { return n; }
    bool validNode(int u) const { return u >= 0 && u < n; }
    Edge* neighbours(int u) const { return validNode(u) ? adj[u] : NULL; }
    Edge* findEdge(int u, int v) const {
        for (Edge* e = neighbours(u); e; e = e->next)
            if (e->to == v) return e;
        return NULL;
    }
    bool addEdge(int u, int v, int cost) {
        if (!validNode(u) || !validNode(v) || u == v || cost < 0 || findEdge(u, v))
            return false;
        Edge* a = new Edge(v, cost); a->next = adj[u]; adj[u] = a;
        Edge* b = new Edge(u, cost); b->next = adj[v]; adj[v] = b;
        return true;
    }
    // Change both directions of a road together (block/open or new cost).
    bool updateRoad(int u, int v, int cost, bool blocked, bool changeCost) {
        Edge* a = findEdge(u, v); Edge* b = findEdge(v, u);
        if (!a || !b || (changeCost && cost < 0)) return false;
        if (changeCost) { a->cost = cost; b->cost = cost; }
        else { a->blocked = blocked; b->blocked = blocked; }
        return true;
    }
    bool setBlocked(int u, int v, bool blocked) { return updateRoad(u, v, 0, blocked, false); }
    bool setCost(int u, int v, int cost) { return updateRoad(u, v, cost, false, true); }
    int roadCost(int u, int v) const { Edge* e = findEdge(u, v); return e ? e->cost : INF; }
    bool isBlocked(int u, int v) const { Edge* e = findEdge(u, v); return e ? e->blocked : true; }
    int edgeCount() const {
        int count = 0;
        for (int i = 0; i < n; i++)
            for (Edge* e = adj[i]; e; e = e->next) count++;
        return count / 2;
    }
    // Breadth First Search from the depot over open roads.
    bool isConnected() const {
        if (n == 0) return false;
        bool seen[MAX_NODES] = {}; int queue[MAX_NODES];
        int front = 0, back = 0;
        queue[back++] = DEPOT; seen[DEPOT] = true;
        while (front < back) {
            int u = queue[front++];
            for (Edge* e = adj[u]; e; e = e->next)
                if (!e->blocked && !seen[e->to]) { seen[e->to] = true; queue[back++] = e->to; }
        }
        return back == n;
    }
};
