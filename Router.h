// Router.h - Ashar (Module A): Dijkstra shortest paths.
// dist[src][v] = minutes, parent[src][v] = previous node on that path.
// A small stack reverses the parent chain into a driving path.
#pragma once
#include "Graph.h"
// Simple stack of ints (lecture 8).
class IntStack {
    int a[MAX_NODES]; int top = 0;
public:
    bool isEmpty() const { return top == 0; }
    void push(int x) { if (top < MAX_NODES) a[top++] = x; }
    int pop() { return top ? a[--top] : -1; }
};
// Min-heap of (node, distance) for Dijkstra, 1-based indexing:
// children of i are 2i and 2i+1, parent is i/2.
class MinHeap {
    int node[5000]; int dist[5000]; int count = 0;
    void swapItems(int i, int j) {
        int t = node[i]; node[i] = node[j]; node[j] = t;
        t = dist[i]; dist[i] = dist[j]; dist[j] = t;
    }
public:
    void push(int v, int d) {
        if (count >= 4999) return;
        node[++count] = v; dist[count] = d;
        int i = count;                             // heapify up
        while (i > 1 && dist[i] < dist[i / 2]) { swapItems(i, i / 2); i = i / 2; }
    }
    bool popMin(int& v, int& d) {
        if (count == 0) return false;
        v = node[1]; d = dist[1];
        node[1] = node[count]; dist[1] = dist[count]; count--;
        int i = 1;                                 // heapify down
        while (true) {
            int left = 2 * i, right = left + 1, smallest = i;
            if (left <= count && dist[left] < dist[smallest]) smallest = left;
            if (right <= count && dist[right] < dist[smallest]) smallest = right;
            if (smallest == i) break;
            swapItems(i, smallest); i = smallest;
        }
        return true;
    }
};
class Router {
    Graph* g = NULL; int n = 0;
    int dist[MAX_NODES][MAX_NODES];
    int parent[MAX_NODES][MAX_NODES];
public:
    void init(Graph* graph) { g = graph; n = graph->size(); refreshAll(); }
    void dijkstra(int src) {
        for (int i = 0; i < n; i++) { dist[src][i] = INF; parent[src][i] = -1; }
        dist[src][src] = 0;
        MinHeap heap; heap.push(src, 0);
        int u, du;
        while (heap.popMin(u, du)) {
            if (du != dist[src][u]) continue;      // old, worse entry: skip
            for (Edge* e = g->neighbours(u); e; e = e->next) {
                if (e->blocked) continue;          // never use a blocked road
                int nd = du + e->cost;             // relaxation step
                if (nd < dist[src][e->to]) {
                    dist[src][e->to] = nd; parent[src][e->to] = u;
                    heap.push(e->to, nd);
                }
            }
        }
    }
    void refreshAll() { for (int s = 0; s < n; s++) dijkstra(s); }
    int d(int u, int v) const {
        return u < 0 || v < 0 || u >= n || v >= n ? INF : dist[u][v];
    }
    // Nodes to drive through (from excluded, to included).
    bool buildPath(int from, int to, int path[], int& count) const {
        count = 0;
        if (d(from, to) == INF) return false;
        IntStack stack;
        for (int x = to; x != from && x != -1; x = parent[from][x]) stack.push(x);
        while (!stack.isEmpty()) path[count++] = stack.pop();
        return true;
    }
    bool pathUsesEdge(int from, int to, int u, int v) const {
        if (d(from, to) == INF) return false;
        for (int x = to; x != from && x != -1; x = parent[from][x]) {
            int p = parent[from][x];
            if ((p == u && x == v) || (p == v && x == u)) return true;
        }
        return false;
    }
};
