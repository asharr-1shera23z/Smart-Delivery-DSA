// Simulator.h - GENERAL file (shared, lead: Ashar)
// Owns the clock and all objects. It is not one member's file: inside,
// each part is marked with its owner's name.
//   Ashar  : road events, replanning, metrics report
//   Rubina : new-package validation, constraint checks
//   Aleena : dispatch, movement, delivery, breakdown/cancel handling
// One simulated minute: events -> assign -> dispatch -> move.
#pragma once
#include "Dispatcher.h"
#include "HashTable.h"
#include "Loader.h"
#include "Metrics.h"
class Simulator {
public:
    Graph graph; Router router;
    Vehicle fleet[MAX_VEHICLES]; int vehicleCount = 0;
    HashTable pkgs; Package* all[MAX_PACKAGES]; int pkgCount = 0;
    Event events[MAX_EVENTS]; int eventCount = 0, eventIndex = 0;
    Dispatcher disp; Metrics metrics;
    int now = 0, maxCapacity = 0;
    bool log = false;
    string folder;
    ~Simulator() { for (int i = 0; i < pkgCount; i++) delete all[i]; }

    // ---- general setup (lead: Ashar) ---------------------------------
    bool load(const string& dataFolder) {
        folder = dataFolder;
        if (!Loader::loadMap(folder, graph)) return false;
        if (!Loader::loadVehicles(folder, fleet, vehicleCount)) return false;
        if (!Loader::loadEvents(folder, events, eventCount)) return false;
        router.init(&graph);
        disp.router = &router; disp.fleet = fleet; disp.vehicleCount = vehicleCount;
        for (int i = 0; i < vehicleCount; i++)
            if (fleet[i].capacity > maxCapacity) maxCapacity = fleet[i].capacity;
        return true;
    }
    void addManualEvent(const Event& e) {           // menu: live event
        if (eventCount < MAX_EVENTS) events[eventCount++] = e;
        Loader::sortEvents(events, eventIndex, eventCount);
    }
    Package* findPackage(const string& id) { return pkgs.search(id); }
    int findVehicle(const string& id) const {
        for (int i = 0; i < vehicleCount; i++) if (fleet[i].id == id) return i;
        return -1;
    }
    void describe() {
        cout << "Dataset " << folder << ": " << graph.size() << " nodes, "
             << graph.edgeCount() << " roads, connected from depot: "
             << (graph.isConnected() ? "yes" : "no") << "\nVehicles:";
        for (int i = 0; i < vehicleCount; i++)
            cout << " " << fleet[i].id << "(" << fleet[i].capacity << "kg)";
        cout << "\nTimed records (packages + events): " << eventCount << "\n";
    }
    void run(bool smart, bool showLog) {
        disp.smart = smart; disp.log = showLog; log = showLog;
        for (now = 0; now <= 20000; now++) {
            disp.now = now;
            while (eventIndex < eventCount && events[eventIndex].time <= now)
                processEvent(events[eventIndex++]);
            disp.noFutureEvents = eventIndex >= eventCount;
            disp.assignPending();
            decideDispatch(disp.lightestWaiting());
            moveVehicles();
            if (finished()) break;
        }
        metrics.undelivered = 0;
        for (int i = 0; i < pkgCount; i++)
            if (all[i]->status != DELIVERED && all[i]->status != CANCELLED)
                metrics.undelivered++;
    }
    bool finished() {
        if (eventIndex < eventCount) return false;
        for (int i = 0; i < vehicleCount; i++) {
            if (fleet[i].status == EN_ROUTE || fleet[i].status == RETURNING) return false;
            if (fleet[i].status == AT_DEPOT && !fleet[i].route.isEmpty()) return false;
        }
        if (disp.pendingCount() == 0) return true;
        int lightest = disp.lightestWaiting();     // could anyone still load?
        for (int i = 0; i < vehicleCount; i++)
            if (lightest > 0 && fleet[i].canLoad(lightest)) return false;
        return true;    // unreachable cargo or no usable vehicle: report it
    }

    // ---- events: small handler per type ------------------------------
    void processEvent(const Event& e) {
        if (e.type == "NEW") newPackage(e);                       // Rubina
        else if (e.type == "PRIORITY") priorityEvent(e);          // Aleena
        else if (e.type == "CANCEL") cancelEvent(e);              // Aleena
        else if (e.type == "VDOWN" || e.type == "VUP") vehicleEvent(e);  // Aleena
        else if (e.type == "BLOCK" || e.type == "OPEN" || e.type == "TRAFFIC")
            roadEvent(e);                                         // Ashar
        else disp.logLine("Unknown event " + e.type + " ignored");
        verifyConstraints();                                      // Rubina
    }
    // Rubina: check a new package, then register it everywhere.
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

    //Aleena: priority change
    void priorityEvent(const Event& e) {
        Package* p = findPackage(e.a);
        //check package and priority 
        if(p == NULL || p->status == DELIVERED || 
        p->status == CANCELLED || e.x < NORMAL || e.x > URGENT) {
            disp.logLine("PRIORITY " + e.a + " ignored (unknown, finished or bad value)");
        }
        //update priority and vehicle route.
        p->priority = e.x;
        int vi = disp.onPriorityChange(p);

        if(vi >= 0 && disp.smart && fleet[vi].status == EN_ROUTE) {
            reorderEnRoute(fleet[vi]);
            rebuildPath(fleet[vi]);
        }
        disp.logLine("PRIORITY " + p->id + " is now " + to_string(e.x));
    }   
    // Aleena: cancel a package.
    void cancelEvent(const Event& e) {
        Package* p = findPackage(e.a);
        // Check if package can be cancelled.
        if (p == NULL || p->status == DELIVERED || p->status == CANCELLED) {
            disp.logLine("CANCEL " + e.a + " ignored (unknown or already finished)");
            return;
        }
        // Remove package from pending list.
        if (p->status == PENDING || p->status == UNREACHABLE)
            disp.removePending(p);
        int vi = findVehicle(p->vehicleId);
        //Remove package from vehicle if it is assigned.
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

    //Aleena: handle vehicle breakdown and recovery.
    void vehicleEvent(const Event& e) {
        int vi = findVehicle(e.a);
        //Check if vehicle exists.
        if (vi == -1) {
            disp.logLine(e.type + " " + e.a + " ignored (unknown vehicle)");
            return;
        }
        Vehicle& v = fleet[vi];
        //Bring vehicle back to service.
        if (e.type == "VUP") {
            v.status = AT_DEPOT;
            v.currentNode = DEPOT;
            disp.logLine(v.id + " is back in service at the depot");
            return;
        }
        //Ignore if vehicle is already down.
        if (v.status == DOWN) {
            disp.logLine("VDOWN " + e.a + " ignored");
            return;
        }
        //Send all packages back to pending list.
        while (!v.route.isEmpty()) {
            Package* p = v.route.first()->pkg;
            disp.unloadToPending(v, p, "vehicle " + v.id + " broke down");
        }
        //Reset vehicle information after breakdown.
        v.path.clear();
        v.nextNode = -1;
        v.load = 0;
        v.firstLoadTime = -1;
        v.returningHome = false;
        v.currentNode = DEPOT;
        v.status = DOWN;
        disp.logLine(v.id + " is DOWN; its packages are pending again");
    }

    // ---- Ashar: road changes and replanning --------------------------
    bool routeUsesEdge(Vehicle& v, int u, int vv) {
        if (v.status == DOWN) return false;
        int start = v.nextNode != -1 ? v.nextNode : v.currentNode;
        int prev = v.nextNode;                      // future road segments
        for (int i = 0; i < v.path.size(); i++) {
            int node = v.path.at(i);
            if ((prev == u && node == vv) || (prev == vv && node == u)) return true;
            prev = node;
        }
        if (v.route.isEmpty())
            return v.status == RETURNING && router.pathUsesEdge(start, DEPOT, u, vv);
        for (Stop* s = v.route.first(); s; s = s->next) {
            if (router.pathUsesEdge(start, s->pkg->dest, u, vv)) return true;
            start = s->pkg->dest;
        }
        return router.pathUsesEdge(start, DEPOT, u, vv);
    }
    void reorderEnRoute(Vehicle& v) {
        int startNode = v.nextNode != -1 ? v.nextNode : v.currentNode;
        int startTime = v.nextNode != -1 ? v.arriveAt : max(now, v.serviceUntil);
        disp.orderStops(v, startNode, startTime);
    }
    void rebuildPath(Vehicle& v) {
        if (v.status == DOWN || v.status == AT_DEPOT || v.nextNode == -1) return;
        int target = v.returningHome || v.route.isEmpty()
                         ? DEPOT : v.route.first()->pkg->dest;
        int path[MAX_NODES]; int count = 0;
        v.path.clear();
        if (router.buildPath(v.nextNode, target, path, count))
            for (int i = 0; i < count; i++) v.path.enqueue(path[i]);
        // if unreachable, tickVehicle handles it when the vehicle arrives
    }
    void roadEvent(const Event& e) {
        metrics.startTimer();
        int oldCost = graph.roadCost(e.x, e.y);
        bool worsening = e.type == "BLOCK" || (e.type == "TRAFFIC" && e.z > oldCost);
        bool affected[MAX_VEHICLES];
        for (int i = 0; i < vehicleCount; i++)
            affected[i] = worsening ? routeUsesEdge(fleet[i], e.x, e.y)
                                    : fleet[i].status == EN_ROUTE ||
                                      fleet[i].status == RETURNING ||
                                      !fleet[i].route.isEmpty();
        bool ok = false;
        if (e.type == "BLOCK") ok = graph.setBlocked(e.x, e.y, true);
        if (e.type == "OPEN") ok = graph.setBlocked(e.x, e.y, false);
        if (e.type == "TRAFFIC") ok = graph.setCost(e.x, e.y, e.z);
        if (!ok) {
            disp.logLine(e.type + " " + to_string(e.x) + "-" + to_string(e.y) +
                         " rejected (no such road)");
            return;
        }
        router.refreshAll();                        // new shortest paths
        disp.refreshPriorities();                   // scores use distances
        string names;
        for (int i = 0; i < vehicleCount; i++) {
            if (!affected[i]) continue;
            Vehicle& v = fleet[i];
            if (!names.empty()) names += ", ";
            names += v.id;
            if (v.status == AT_DEPOT) disp.orderStops(v, DEPOT, now);
            else if (v.status == EN_ROUTE || v.status == RETURNING) {
                if (disp.smart && !v.route.isEmpty()) reorderEnRoute(v);
                rebuildPath(v);
            }
        }
        disp.logLine(e.type + " road " + to_string(e.x) + "-" + to_string(e.y) +
                     " | affected: " + (names.empty() ? string("none") : names));
        for (int i = 0; i < vehicleCount; i++)
            if (affected[i] && fleet[i].status == EN_ROUTE)
                disp.logLine(fleet[i].id + " revised route " + disp.routeText(fleet[i]));
        metrics.stopTimer();
    }
// Aleena: dispatch vehicles and manage movement.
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

    //Aleena: move vehicle and deliver packages.
    void tickVehicle(Vehicle& v) {
        for (int i = 0; i < 200; i++) {
        // Move to the next road node.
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
        // Return to depot after delivery.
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
    // ---- Rubina: hard-constraint check after every event -------------
    bool verifyConstraints() {
        metrics.constraintChecks++;
        int errors = 0;

        for (int i = 0; i < vehicleCount; i++) {
            Vehicle& v = fleet[i];

            // H1: vehicle load must match route weight and stay within capacity
            if (v.load != v.route.totalWeight() || v.load > v.capacity) {
                errors++;
            }

            // H2: a DOWN vehicle must have an empty route and zero load
            if (v.status == DOWN && (!v.route.isEmpty() || v.load != 0)) {
                errors++;
            }

            // H4: no upcoming path segment may use a blocked road
            int prev = v.nextNode;
            for (int j = 0; j < v.path.size(); j++) {
                int nextHop = v.path.at(j);
                if (graph.isBlocked(prev, nextHop)) {
                    errors++;
                }
                prev = nextHop;
            }
        }

        // H3: no package may appear on more than one vehicle route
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

    // ---- general report (lead: Ashar, metrics) -----------------------
    void printReport() {
        cout << "Delivered " << metrics.delivered << ", late " << metrics.late
             << ", undelivered " << metrics.undelivered
             << " | constraint checks " << metrics.constraintChecks
             << ", failures " << metrics.constraintFailures << "\n";
        int shown = 0;
        for (int i = 0; i < pkgCount && shown < 25; i++) {
            Package* p = all[i];
            bool late = p->status == DELIVERED && p->deliveredAt > p->deadline;
            bool outstanding = p->status != DELIVERED && p->status != CANCELLED;
            if (late || outstanding) {
                cout << "  " << p->id << " " << statusName(p->status)
                     << " deadline " << p->deadline;
                if (late) cout << " delivered " << p->deliveredAt;
                if (!p->reason.empty()) cout << " | " << p->reason;
                cout << "\n"; shown++;
            }
        }
    }
};
