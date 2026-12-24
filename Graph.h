
#pragma once
#include "Types.h"

class Graph {
    int n = 0;
    Edge* adj[MAX_NODES];

public:
    Graph() {
        for (int i = 0; i < MAX_NODES; i++) {
            adj[i] = NULL;
        }
    }

    void init(int nodes) {
        n = nodes;
        for (int i = 0; i < MAX_NODES; i++) {
            adj[i] = NULL;
    }
    }
    int size() const {
        return n;
    }

    bool validNode(int node) const {
        return node >= 0 && node < n;
    }

    Edge* neighbours(int node) const {
        if (validNode(node)) {
            return adj[node];
        }
        return NULL;
    }

    Edge* findEdge(int from, int to) const {
        Edge* temp = neighbours(from);

        while (temp != NULL) {
            if (temp->to == to) {
                return temp;
            }
            temp = temp->next;
        }
        return NULL;
    }

    // Add an undirected road
    bool addEdge(int from, int to, int cost) {

        if (!validNode(from) || !validNode(to)) {
            return false;
        }
        if (from == to || cost < 0) {
            return false;
        }
        if (findEdge(from, to) != NULL) {
            return false;
        }

        // Road from first node to second node
        Edge* road1 = new Edge(to, cost);
        road1->next = adj[from];
        adj[from] = road1;

        Edge* road2 = new Edge(from, cost);
        road2->next = adj[to];
        adj[to] = road2;

        return true;
    }

    bool updateRoad(int from, int to, int cost,
                    bool blocked, bool changeCost) {

        Edge* road1 = findEdge(from, to);
        Edge* road2 = findEdge(to, from);

        if (road1 == NULL || road2 == NULL) {
            return false;
        }

        if (changeCost && cost < 0) {
            return false;
        }

        if (changeCost) {
            road1->cost = cost;
            road2->cost = cost;
        }
        else {
            road1->blocked = blocked;
            road2->blocked = blocked;
        }

        return true;
    }

    // Block or open a road
    bool setBlocked(int from, int to, bool blocked) {

        return updateRoad(from, to, 0, blocked, false);
    }

    // Change the travel cost of a road
    bool setCost(int from, int to, int cost) {

        return updateRoad(from, to, cost, false, true);
    }

    // Return the cost of a road
    int roadCost(int from, int to) const {

        Edge* road = findEdge(from, to);

        if (road != NULL) {
            return road->cost;
        }

        return INF;
    }

    // Check if a road is blocked
    bool isBlocked(int from, int to) const {

        Edge* road = findEdge(from, to);

        if (road != NULL) {
            return road->blocked;
        }

        return true;
    }

    // Count total roads in the graph
    int edgeCount() const {

        int count = 0;

        for (int i = 0; i < n; i++) {

            Edge* temp = adj[i];

            while (temp != NULL) {
                count++;
                temp = temp->next;
            }
        }

        return count / 2;
    }

    // Check connectivity using BFS
    bool isConnected() const {

        if (n == 0) {
            return false;
        }

        bool visited[MAX_NODES] = {};
        int queue[MAX_NODES];

        int front = 0;
        int rear = 0;

        // Start BFS from the depot
        queue[rear] = DEPOT;
        rear++;

        visited[DEPOT] = true;

        while (front < rear) {

            int current = queue[front];
            front++;

            Edge* temp = adj[current];

            while (temp != NULL) {

                int nextNode = temp->to;

                if (!temp->blocked && !visited[nextNode]) {

                    visited[nextNode] = true;

                    queue[rear] = nextNode;
                    rear++;
                }

                temp = temp->next;
            }
        }

        // All nodes must be reachable
        return rear == n;
    }
};
