// Simulator.h - Shared file (lead: Ashar)
#pragma once
#include "Dispatcher.h"
#include "HashTable.h"
#include "Loader.h"
#include "Metrics.h"
#include <algorithm>

class Simulator {
public:
    Graph graph;
    Router router;
    Vehicle fleet[MAX_VEHICLES];
    int vehicleCount = 0;
    HashTable pkgs;
    Package* all[MAX_PACKAGES];
    int pkgCount = 0;
    Event events[MAX_EVENTS];
    int eventCount = 0;
    int eventIndex = 0;
    Dispatcher disp;
    Metrics metrics;
    int now = 0;
    int maxCapacity = 0;
    bool log = false;
    string folder;

    ~Simulator() {
        for (int i = 0; i < pkgCount; i++) {
            delete all[i];
        }
    }

    // General setup and simulation - Ashar
    bool load(const string& dataFolder) {
        folder = dataFolder;
        if (!Loader::loadMap(folder, graph))
            return false;
        if (!Loader::loadVehicles(folder, fleet, vehicleCount))
            return false;
        if (!Loader::loadEvents(folder, events, eventCount))
            return false;
        router.init(&graph);
        disp.router = &router;
        disp.fleet = fleet;
        disp.vehicleCount = vehicleCount;
        for (int i = 0; i < vehicleCount; i++) {
            if (fleet[i].capacity > maxCapacity) {
                maxCapacity = fleet[i].capacity;
            }
        }
        return true;
    }

    void addManualEvent(const Event& event) {
        if (eventCount < MAX_EVENTS) {
            events[eventCount] = event;
            eventCount++;
        }
        Loader::sortEvents(events, eventIndex, eventCount);
    }

    Package* findPackage(const string& id) {
        return pkgs.search(id);
    }

    int findVehicle(const string& id) const {
        for (int i = 0; i < vehicleCount; i++) {
            if (fleet[i].id == id)
                return i;
        }
        return -1;
    }

    void describe() {
        cout << "\n==============================================\n";
        cout << "              DATASET OVERVIEW\n";
        cout << "==============================================\n";
        cout << "Dataset          : " << folder << "\n";
        cout << "Locations        : " << graph.size() << "\n";
        cout << "Roads            : " << graph.edgeCount() << "\n";
        cout << "Depot connected  : ";
        if (graph.isConnected()) {
            cout << "Yes\n";
        } else {
            cout << "No\n";
        }
        cout << "Timed records    : " << eventCount << "\n";
        cout << "\nVEHICLES (" << vehicleCount << ")\n";
        cout << left << setw(16) << "Vehicle" << "Capacity (kg)\n";
        cout << "-------------------------------\n";
        for (int i = 0; i < vehicleCount; i++) {
            cout << left << setw(16) << fleet[i].id << fleet[i].capacity << "\n";
        }
        cout << right << "==============================================\n";
    }

    // One minute: events, assignment, dispatch, movement
    void run(bool smart, bool showLog) {
        disp.smart = smart;
        disp.log = showLog;
        log = showLog;
        for (now = 0; now <= 20000; now++) {
            disp.now = now;
            while (eventIndex < eventCount && events[eventIndex].time <= now) {
                int index = eventIndex;
                eventIndex++;
                processEvent(events[index]);
            }
            disp.noFutureEvents = eventIndex >= eventCount;
            disp.assignPending();
            decideDispatch(disp.lightestWaiting());
            moveVehicles();
            if (finished())
                break;
        }
        metrics.undelivered = 0;
        for (int i = 0; i < pkgCount; i++) {
            int status = all[i]->status;
            if (status != DELIVERED && status != CANCELLED) {
                metrics.undelivered++;
            }
        }
    }

    bool finished() {
        if (eventIndex < eventCount)
            return false;
        for (int i = 0; i < vehicleCount; i++) {
            Vehicle& vehicle = fleet[i];
            if (vehicle.status == EN_ROUTE || vehicle.status == RETURNING)
                return false;
            if (vehicle.status == AT_DEPOT && !vehicle.route.isEmpty())
                return false;
        }
        if (disp.pendingCount() == 0)
            return true;
        int lightest = disp.lightestWaiting();
        for (int i = 0; i < vehicleCount; i++) {
            if (lightest > 0 && fleet[i].canLoad(lightest))
                return false;
        }
        return true;
    }

    // Send each event to its handler
    void processEvent(const Event& event) {
        if (event.type == "NEW") {
            newPackage(event);
        } else if (event.type == "PRIORITY") {
            priorityEvent(event);
        } else if (event.type == "CANCEL") {
            cancelEvent(event);
        } else if (event.type == "VDOWN" || event.type == "VUP") {
            vehicleEvent(event);
        } else if (event.type == "BLOCK" || event.type == "OPEN" ||
                   event.type == "TRAFFIC") {
            roadEvent(event);
        } else {
            disp.logLine("Unknown event " + event.type + " ignored");
        }
        verifyConstraints();
    }

    // Package registration - Rubina
    void newPackage(const Event& e) {
        string why = "";
        if (e.a.empty()) {
            why = "empty id";
        } else if (findPackage(e.a) != NULL) {
            why = "duplicate id";
        } else if (!graph.validNode(e.x)) {
            why = "unknown destination node";
        } else if (e.y <= 0) {
            why = "weight must be positive";
        } else if (e.y > maxCapacity) {
            why = "heavier than every vehicle";
        } else if (e.z < NORMAL || e.z > URGENT) {
            why = "priority must be 1, 2 or 3";
        } else if (e.w < 0) {
            why = "negative deadline";
        }
        if (!why.empty() || pkgCount >= MAX_PACKAGES) {
            disp.logLine("REJECTED package " + e.a + " (" + why + ")");
            return;
        }
        Package* p = new Package();
        p->id = e.a;
        p->dest = e.x;
        p->weight = e.y;
        p->priority = e.z;
        p->deadline = e.w;
        p->arrival = now;
        p->status = PENDING;
        all[pkgCount] = p;
        pkgCount++;
        pkgs.insert(p->id, p);
        disp.addPending(p);
        disp.logLine("NEW " + p->id + " -> node " + to_string(p->dest) + ", " +
                     to_string(p->weight) + "kg, priority " + to_string(p->priority) +
                     ", deadline " + to_string(p->deadline));
    }

    // Package and vehicle events - Aleena
    void priorityEvent(const Event& e) {
        Package* p = findPackage(e.a);
        if (p == NULL || p->status == DELIVERED ||
            p->status == CANCELLED || e.x < NORMAL || e.x > URGENT) {
            disp.logLine("PRIORITY " + e.a + " ignored (unknown, finished or bad value)");
            return;
        }
        p->priority = e.x;
        int vi = disp.onPriorityChange(p);
        if (vi >= 0 && disp.smart && fleet[vi].status == EN_ROUTE) {
            reorderEnRoute(fleet[vi]);
            rebuildPath(fleet[vi]);
        }
        disp.logLine("PRIORITY " + p->id + " is now " + to_string(e.x));
    }

    void cancelEvent(const Event& e) {
        Package* p = findPackage(e.a);
        if (p == NULL || p->status == DELIVERED || p->status == CANCELLED) {
            disp.logLine("CANCEL " + e.a + " ignored (unknown or already finished)");
            return;
        }
        if (p->status == PENDING || p->status == UNREACHABLE)
            disp.removePending(p);
        int vi = findVehicle(p->vehicleId);
        if (vi >= 0 && fleet[vi].route.contains(p->id)) {
            disp.removeFromVehicle(fleet[vi], p);
            if (fleet[vi].status == AT_DEPOT)
                disp.orderStops(fleet[vi], DEPOT, now);
            else
                rebuildPath(fleet[vi]);
        }
        p->status = CANCELLED;
        p->reason = "cancelled by customer";
        disp.logLine("CANCEL " + p->id);
    }

    void vehicleEvent(const Event& e) {
        int vi = findVehicle(e.a);
        if (vi == -1) {
            disp.logLine(e.type + " " + e.a + " ignored (unknown vehicle)");
            return;
        }
        Vehicle& v = fleet[vi];
        if (e.type == "VUP") {
            v.status = AT_DEPOT;
            v.currentNode = DEPOT;
            disp.logLine(v.id + " is back in service at the depot");
            return;
        }
        if (v.status == DOWN) {
            disp.logLine("VDOWN " + e.a + " ignored");
            return;
        }
        while (!v.route.isEmpty()) {
            Package* p = v.route.first()->pkg;
            disp.unloadToPending(v, p, "vehicle " + v.id + " broke down");
        }
        v.path.clear();
        v.nextNode = -1;
        v.load = 0;
        v.firstLoadTime = -1;
        v.returningHome = false;
        v.currentNode = DEPOT;
        v.status = DOWN;
        disp.logLine(v.id + " is DOWN; its packages are pending again");
    }

    // Road changes and replanning - Ashar
    bool routeUsesEdge(Vehicle& vehicle, int from, int to) {
        if (vehicle.status == DOWN)
            return false;
        // Replanning starts after the road already being travelled.
        int start = vehicle.currentNode;
        if (vehicle.nextNode != -1) {
            start = vehicle.nextNode;
        }
        int previous = vehicle.nextNode;
        for (int i = 0; i < vehicle.path.size(); i++) {
            int node = vehicle.path.at(i);
            if ((previous == from && node == to) ||
                (previous == to && node == from)) {
                return true;
            }
            previous = node;
        }
        if (vehicle.route.isEmpty()) {
            if (vehicle.status == RETURNING)
                return router.pathUsesEdge(start, DEPOT, from, to);
            return false;
        }
        Stop* stop = vehicle.route.first();
        while (stop != NULL) {
            int destination = stop->pkg->dest;
            if (router.pathUsesEdge(start, destination, from, to))
                return true;
            start = destination;
            stop = stop->next;
        }
        return router.pathUsesEdge(start, DEPOT, from, to);
    }

    void reorderEnRoute(Vehicle& vehicle) {
        int startNode = vehicle.currentNode;
        int startTime = max(now, vehicle.serviceUntil);
        if (vehicle.nextNode != -1) {
            startNode = vehicle.nextNode;
            startTime = vehicle.arriveAt;
        }
        disp.orderStops(vehicle, startNode, startTime);
    }

    void rebuildPath(Vehicle& vehicle) {
        if (vehicle.status == DOWN || vehicle.status == AT_DEPOT ||
            vehicle.nextNode == -1) {
            return;
        }
        int target = DEPOT;
        if (!vehicle.returningHome && !vehicle.route.isEmpty()) {
            target = vehicle.route.first()->pkg->dest;
        }
        int path[MAX_NODES];
        int count = 0;
        vehicle.path.clear();
        if (router.buildPath(vehicle.nextNode, target, path, count)) {
            for (int i = 0; i < count; i++) {
                vehicle.path.enqueue(path[i]);
            }
        }
        // Movement handler deals with an unreachable target on arrival.
    }

    void roadEvent(const Event& event) {
        metrics.startTimer();
        int from = event.x;
        int to = event.y;
        int oldCost = graph.roadCost(from, to);
        bool worsening = false;
        if (event.type == "BLOCK" ||
            (event.type == "TRAFFIC" && event.z > oldCost)) {
            worsening = true;
        }
        // Identify affected routes before changing the graph.
        bool affected[MAX_VEHICLES];
        for (int i = 0; i < vehicleCount; i++) {
            Vehicle& vehicle = fleet[i];
            if (worsening) {
                affected[i] = routeUsesEdge(vehicle, from, to);
            } else {
                affected[i] = vehicle.status == EN_ROUTE ||
                              vehicle.status == RETURNING ||
                              !vehicle.route.isEmpty();
            }
        }
        bool updated = false;
        if (event.type == "BLOCK") {
            updated = graph.setBlocked(from, to, true);
        } else if (event.type == "OPEN") {
            updated = graph.setBlocked(from, to, false);
        } else if (event.type == "TRAFFIC") {
            updated = graph.setCost(from, to, event.z);
        }
        string road = to_string(from) + "-" + to_string(to);
        if (!updated) {
            disp.logLine("[ROAD] " + event.type + " " + road +
                         " rejected (invalid road or cost)");
            return;
        }
        // Recalculate distances and update pending-package scores.
        router.refreshAll();
        disp.refreshPriorities();
        string names;
        for (int i = 0; i < vehicleCount; i++) {
            if (!affected[i])
                continue;
            Vehicle& vehicle = fleet[i];
            if (!names.empty()) {
                names += ", ";
            }
            names += vehicle.id;
            if (vehicle.status == AT_DEPOT) {
                disp.orderStops(vehicle, DEPOT, now);
            } else if (vehicle.status == EN_ROUTE || vehicle.status == RETURNING) {
                if (disp.smart && !vehicle.route.isEmpty()) {
                    reorderEnRoute(vehicle);
                }
                rebuildPath(vehicle);
            }
        }
        if (names.empty()) {
            names = "none";
        }
        disp.logLine("[ROAD] " + event.type + " " + road + " | Affected: " + names);
        for (int i = 0; i < vehicleCount; i++) {
            if (affected[i] && fleet[i].status == EN_ROUTE) {
                disp.logLine("[REPLAN] " + fleet[i].id + " | Route: " +
                             disp.routeText(fleet[i]));
            }
        }
        metrics.stopTimer();
    }

    // Vehicle dispatch and movement - Aleena
    void decideDispatch(int lightest) {
        for (int i = 0; i < vehicleCount; i++) {
            Vehicle& v = fleet[i];
            if (v.status == AT_DEPOT && !v.route.isEmpty()) {
                disp.computePlan(v, DEPOT, now);
                string reason = disp.departureReason(v, lightest);
                if (reason != "")
                    departVehicle(v, reason);
            }
        }
    }

    void departVehicle(Vehicle& v, const string& reason) {
        v.status = EN_ROUTE;
        metrics.trips++;
        metrics.utilSum += (double)v.load / v.capacity;
        for (Stop* s = v.route.first(); s != NULL; s = s->next)
            s->pkg->status = IN_TRANSIT;
        disp.logLine(v.id + " departs (" + reason + ", " + to_string(v.load) + "/" +
                     to_string(v.capacity) + "kg) | route " + disp.routeText(v));
        startLeg(v, v.route.first()->pkg->dest);
    }

    void startSegment(Vehicle& v, int next) {
        v.nextNode = next;
        v.legCost = graph.roadCost(v.currentNode, next);
        if (v.legCost == INF)
            v.legCost = 0;
        v.arriveAt = now + v.legCost;
    }

    bool startLeg(Vehicle& v, int target) {
        int path[MAX_NODES];
        int count = 0;
        v.path.clear();
        if (!router.buildPath(v.currentNode, target, path, count)) {
            v.nextNode = -1;
            return false;
        }
        for (int i = 1; i < count; i++)
            v.path.enqueue(path[i]);
        if (count > 0)
            startSegment(v, path[0]);
        else
            v.nextNode = -1;
        return true;
    }

    void moveVehicles() {
        for (int i = 0; i < vehicleCount; i++) {
            if (fleet[i].status == EN_ROUTE || fleet[i].status == RETURNING)
                tickVehicle(fleet[i]);
        }
    }

    void deliverFirst(Vehicle& v) {
        Package* p = v.route.removeFirst();
        v.load = v.load - p->weight;
        p->status = DELIVERED;
        p->deliveredAt = now;
        metrics.recordDelivery(p);
        v.serviceUntil = now + SERVICE_TIME;
        disp.logLine(p->id + " delivered by " + v.id +
                     (now <= p->deadline ? " on time"
                                         : " LATE (deadline " + to_string(p->deadline) + ")"));
    }

    void unloadAllToPending(Vehicle& v, const string& reason) {
        while (!v.route.isEmpty()) {
            Package* p = v.route.first()->pkg;
            disp.unloadToPending(v, p, reason);
        }
    }

    void tickVehicle(Vehicle& v) {
        for (int i = 0; i < 200; i++) {
            if (v.nextNode != -1) {
                if (now < v.arriveAt)
                    return;
                metrics.travel += v.legCost;
                v.currentNode = v.nextNode;
                v.nextNode = -1;
                if (!v.path.isEmpty()) {
                    int next = v.path.dequeue();
                    startSegment(v, next);
                    if (v.legCost > 0)
                        return;
                }
                continue;
            }
            if (now < v.serviceUntil)
                return;
            if (v.route.isEmpty() || v.returningHome) {
                if (v.currentNode == DEPOT) {
                    if (v.returningHome)
                        unloadAllToPending(v, "destination unreachable, returned to depot");
                    v.returningHome = false;
                    v.status = AT_DEPOT;
                    v.firstLoadTime = -1;
                    disp.logLine(v.id + " back at depot");
                    return;
                }
                v.status = RETURNING;
                if (startLeg(v, DEPOT)) {
                    if (v.legCost > 0)
                        return;
                    continue;
                }
                v.serviceUntil = now + 1;
                return;
            }
            Package* p = v.route.first()->pkg;
            if (v.currentNode == p->dest) {
                deliverFirst(v);
                return;
            }
            v.status = EN_ROUTE;
            if (startLeg(v, p->dest)) {
                if (v.legCost > 0)
                    return;
                continue;
            }
            disp.logLine(v.id + " cannot reach node " + to_string(p->dest) +
                         " for " + p->id);
            if (v.currentNode == DEPOT) {
                unloadAllToPending(v, "no open road to destination");
                v.status = AT_DEPOT;
                return;
            }
            v.returningHome = true;
        }
    }

    // Constraint checks - Rubina
    bool verifyConstraints() {
        metrics.constraintChecks++;
        int errors = 0;
        for (int i = 0; i < vehicleCount; i++) {
            Vehicle& v = fleet[i];
            if (v.load != v.route.totalWeight() || v.load > v.capacity) {
                errors++;
            }
            if (v.status == DOWN && (!v.route.isEmpty() || v.load != 0)) {
                errors++;
            }
            int prev = v.nextNode;
            for (int j = 0; j < v.path.size(); j++) {
                int nextHop = v.path.at(j);
                if (graph.isBlocked(prev, nextHop)) {
                    errors++;
                }
                prev = nextHop;
            }
        }
        for (int i = 0; i < vehicleCount; i++) {
            Stop* s = fleet[i].route.first();
            while (s != NULL) {
                int seen = 0;
                for (int j = 0; j < vehicleCount; j++) {
                    if (fleet[j].route.contains(s->pkg->id)) {
                        seen++;
                    }
                }
                if (seen > 1) {
                    errors++;
                }
                s = s->next;
            }
        }
        if (errors > 0) {
            metrics.constraintFailures += errors;
            disp.logLine("CONSTRAINT FAIL: " + to_string(errors) + " problem(s)");
        }
        return errors == 0;
    }

    // Final simulation report - Ashar
    void printReport() {
        cout << "\n==============================================================\n";
        cout << "                    SIMULATION RESULTS\n";
        cout << "==============================================================\n";
        cout << "Delivered packages   : " << metrics.delivered << "\n";
        cout << "On-time deliveries   : " << metrics.delivered - metrics.late << "\n";
        cout << "Late deliveries      : " << metrics.late << "\n";
        cout << "Undelivered packages : " << metrics.undelivered << "\n";
        cout << "Total travel (min)   : " << metrics.travel << "\n";
        cout << "Vehicle trips        : " << metrics.trips << "\n";
        cout << "Constraint checks    : " << metrics.constraintChecks << "\n";
        cout << "Constraint failures  : " << metrics.constraintFailures << "\n";
        cout << "\nLATE / OUTSTANDING PACKAGES\n";
        cout << "--------------------------------------------------------------\n";
        cout << left << setw(12) << "Package" << setw(16) << "Status"
             << right << setw(10) << "Deadline" << setw(12) << "Delivered"
             << "  Reason\n";
        cout << "--------------------------------------------------------------\n";
        int shown = 0;
        int total = 0;
        for (int i = 0; i < pkgCount; i++) {
            Package* package = all[i];
            bool late = package->status == DELIVERED &&
                        package->deliveredAt > package->deadline;
            bool outstanding = package->status != DELIVERED &&
                               package->status != CANCELLED;
            if (!late && !outstanding)
                continue;
            total++;
            if (shown >= 25)
                continue;
            cout << left << setw(12) << package->id
                 << setw(16) << statusName(package->status)
                 << right << setw(10) << package->deadline;
            if (late) {
                cout << setw(12) << package->deliveredAt;
            } else {
                cout << setw(12) << "-";
            }
            cout << "  " << package->reason << "\n";
            shown++;
        }
        if (shown == 0) {
            cout << "None\n";
        } else if (total > shown) {
            cout << "... " << total - shown << " more package(s) not shown.\n";
        }
        cout << "==============================================================\n";
    }
};
