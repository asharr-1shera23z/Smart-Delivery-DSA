// tests.cpp - Shared file: data structure and simulation tests
#include "Simulator.h"

int passed = 0;
int failed = 0;

void check(bool ok, const string& name) {
    if (ok) {
        passed++;
        cout << "[PASS] " << name << "\n";
    } else {
        failed++;
        cout << "[FAIL] " << name << "\n";
    }
}

Package* makePkg(const string& id, long long key, int deadline) {
    Package* p = new Package();
    p->id = id;
    p->key = key;
    p->deadline = deadline;
    p->weight = 10;
    return p;
}

int main() {
    cout << "==============================================================\n"
         << "                   SMART DELIVERY - TESTS\n"
         << "==============================================================\n";

    // Max-heap
    cout << "\n[1] PACKAGE PRIORITY QUEUE\n";
    PackagePQ pq;
    Package* a = makePkg("P1", 40, 100);
    Package* b = makePkg("P2", 90, 100);
    Package* c = makePkg("P3", 60, 100);
    pq.insert(a);
    pq.insert(b);
    pq.insert(c);
    check(pq.peek() == b, "heap root is the highest key");
    a->key = 110;
    pq.updateKey(a);
    check(pq.peek() == a && a->heapIndex == 1, "updateKey moves package to root");
    pq.removeAt(b->heapIndex);
    check(b->heapIndex == -1 && pq.size() == 2, "removeAt removes from the middle");
    check(pq.extractMax() == a && pq.extractMax() == c, "extractMax order");
    Package* d = makePkg("P4", 50, 80);
    Package* e = makePkg("P5", 50, 60);
    pq.insert(d);
    pq.insert(e);
    check(pq.peek() == e, "equal keys: earlier deadline first");

    // Hash table
    cout << "\n[2] HASH TABLE\n";
    HashTable table;
    check(table.insert("P1", a) && table.insert("P2", b), "hash insert");
    check(!table.insert("P1", c), "hash rejects duplicate id");
    check(table.search("P2") == b && table.search("P99") == NULL, "hash search");
    check(table.remove("P1") && table.search("P1") == NULL, "hash remove");

    // Graph, BFS and Dijkstra
    cout << "\n[3] GRAPH AND SHORTEST PATHS\n";
    Graph g;
    g.init(10);
    int roads[][3] = {
        {0, 1, 4}, {1, 2, 3}, {2, 3, 3}, {3, 4, 4},
        {1, 5, 6}, {5, 6, 3}, {6, 3, 7}, {2, 6, 5},
        {0, 7, 5}, {7, 8, 4}, {8, 9, 4}, {9, 4, 6}
    };
    for (int i = 0; i < 12; i++) {
        g.addEdge(roads[i][0], roads[i][1], roads[i][2]);
    }
    check(g.isConnected(), "BFS: map is connected");
    Router router;
    router.init(&g);
    check(router.d(0, 3) == 10, "Dijkstra: 0 to 3 is 10 before the block");
    g.setBlocked(2, 3, true);
    router.refreshAll();
    check(router.d(0, 3) == 19, "Dijkstra: detour 0-1-2-6-3 is 19 after block");
    int path[16];
    int count = 0;
    check(router.buildPath(0, 3, path, count) && count == 4 && path[3] == 3,
          "buildPath returns 1 2 6 3");
    check(router.pathUsesEdge(0, 3, 2, 6) && !router.pathUsesEdge(0, 3, 2, 3),
          "pathUsesEdge sees the detour, not the blocked road");

    // Route list
    cout << "\n[4] VEHICLE ROUTE LIST\n";
    RouteList route;
    route.insertEnd(a);
    route.insertEnd(b);
    route.insertEnd(c);
    check(route.totalWeight() == 30, "route total weight");
    check(route.removePackage("P2") && route.size() == 2, "route remove middle");
    check(route.removeFirst() == a, "route remove first");

    // Mandatory combined scenario
    cout << "\n[5] MANDATORY SCENARIO\n";
    Simulator sim;
    check(sim.load("data/scenario_cc"), "scenario_cc loads");
    sim.run(true, false);
    Package* p9 = sim.findPackage("P9");
    check(p9 && p9->deliveredAt == 24, "proposed: urgent P9 delivered at 24 (deadline 25)");
    check(sim.metrics.delivered == 6 && sim.metrics.late == 0, "proposed: all 6 packages on time");
    check(sim.metrics.constraintFailures == 0, "proposed: hard constraints never broken");
    Simulator base;
    base.load("data/scenario_cc");
    base.run(false, false);
    Package* bp9 = base.findPackage("P9");
    check(bp9 && bp9->deliveredAt > 25, "baseline: P9 is late without the swap");
    check(base.metrics.constraintFailures == 0, "baseline: hard constraints never broken");

    // Dataset sizes
    cout << "\n[6] DATASET TESTS\n";
    const char* folders[3] = {"data/small", "data/medium", "data/large"};
    for (int i = 0; i < 3; i++) {
        Simulator s;
        bool ok = s.load(folders[i]);
        if (ok) {
            s.run(true, false);
        }
        check(ok && s.metrics.delivered > 0 && s.metrics.constraintFailures == 0,
              string("dataset runs clean: ") + folders[i]);
        cout << "       " << folders[i] << ": delivered " << s.metrics.delivered
             << ", delayed " << s.metrics.delayed()
             << ", travel " << s.metrics.travel << "\n";
    }
    delete a;
    delete b;
    delete c;
    delete d;
    delete e;

    cout << "\n==============================================================\n"
         << "                        TEST SUMMARY\n"
         << "Total  : " << passed + failed << "\n"
         << "Passed : " << passed << "\n"
         << "Failed : " << failed << "\n"
         << "==============================================================\n";
    if (failed != 0) {
        return 1;
    }
    return 0;
}
