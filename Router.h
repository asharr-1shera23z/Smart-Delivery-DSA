
// Router.h - Ashar (Module A)
// Shortest paths using Dijkstra's algorithm

#pragma once
#include "Graph.h"

// Array-based stack used to reverse the path
class IntStack {
    int arr[MAX_NODES];
    int top = 0;

public:

    bool isEmpty() const {
        return top == 0;
    }

    void push(int value) {
        if (top < MAX_NODES) {
            arr[top] = value;
            top++;
        }
    }

    int pop() {
        if (isEmpty()) {
            return -1;
        }

        top--;
        return arr[top];
    }
};


// Min-heap storing nodes and their distances
// Index 1 is the root of the heap

class MinHeap {
    int nodes[5000];
    int distances[5000];
    int count = 0;

    // Swap both node and distance together
    void swapItems(int i, int j) {
        int temp = nodes[i];
        nodes[i] = nodes[j];
        nodes[j] = temp;

        temp = distances[i];
        distances[i] = distances[j];
        distances[j] = temp;
    }

public:

    // Insert a node and move it up if needed
    void push(int node, int distance) {

        if (count >= 4999) {
            return;
        }

        count++;
        nodes[count] = node;
        distances[count] = distance;

        int i = count;

        // Heapify up
        while (i > 1 && distances[i] < distances[i / 2]) {
            swapItems(i, i / 2);
            i = i / 2;
        }
    }

    // Remove the node with the smallest distance
    bool popMin(int& node, int& distance) {

        if (count == 0) {
            return false;
        }

        node = nodes[1];
        distance = distances[1];

        // Move the last item to the root
        nodes[1] = nodes[count];
        distances[1] = distances[count];
        count--;

        // Heapify down
        int i = 1;

        while (true) {
            int left = 2 * i;
            int right = left + 1;
            int smallest = i;

            if (left <= count && distances[left] < distances[smallest]) {
                smallest = left;
            }

            if (right <= count && distances[right] < distances[smallest]) {
                smallest = right;
            }

            if (smallest == i) {
                break;
            }

            swapItems(i, smallest);
            i = smallest;
        }

        return true;
    }
};


class Router {
    Graph* g = NULL;
    int n = 0;

    // Shortest distance and previous node for each source
    int dist[MAX_NODES][MAX_NODES];
    int parent[MAX_NODES][MAX_NODES];

public:

    // Connect the router with the road network
    void init(Graph* graph) {
        g = graph;
        n = graph->size();

        refreshAll();
    }

    // Find shortest distances from one source
    void dijkstra(int source) {

        for (int i = 0; i < n; i++) {
            dist[source][i] = INF;
            parent[source][i] = -1;
        }

        dist[source][source] = 0;

        MinHeap heap;
        heap.push(source, 0);

        int current;
        int currentDist;

        while (heap.popMin(current, currentDist)) {

            // Skip old heap entries with outdated distances
            if (currentDist != dist[source][current]) {
                continue;
            }

            Edge* road = g->neighbours(current);

            while (road != NULL) {

                // Only consider open roads
                if (!road->blocked) {

                    int nextNode = road->to;
                    int newDist = currentDist + road->cost;

                    // Update if a shorter path is found
                    if (newDist < dist[source][nextNode]) {

                        dist[source][nextNode] = newDist;
                        parent[source][nextNode] = current;

                        heap.push(nextNode, newDist);
                    }
                }

                road = road->next;
            }
        }
    }

    // Recalculate shortest paths from every location
    void refreshAll() {

        for (int i = 0; i < n; i++) {
            dijkstra(i);
        }
    }

    // Return the shortest distance between two nodes
    int d(int from, int to) const {

        if (from < 0 || to < 0 || from >= n || to >= n) {
            return INF;
        }

        return dist[from][to];
    }

    // Build the driving path, excluding the starting node
    bool buildPath(int from, int to, int path[], int& count) const {

        count = 0;

        if (d(from, to) == INF) {
            return false;
        }

        IntStack stack;
        int current = to;

        // Follow parents from destination to source
        while (current != from && current != -1) {

            stack.push(current);
            current = parent[from][current];
        }

        // Reverse the order using the stack
        while (!stack.isEmpty()) {

            path[count] = stack.pop();
            count++;
        }

        return true;
    }

    // Check whether a path uses a particular road
    bool pathUsesEdge(int from, int to, int u, int v) const {

        if (d(from, to) == INF) {
            return false;
        }

        int current = to;

        while (current != from && current != -1) {

            int previous = parent[from][current];

            // Check both directions of the road
            if ((previous == u && current == v) ||
                (previous == v && current == u)) {
                return true;
            }

            current = previous;
        }

        return false;
    }
};
