// Dispatcher.h - Aleena (Module C): the decisions.
// smart=true  Proposed: priority heap + nearest-stop grouping +
//             tight-deadline ordering + swap for urgent cargo.
// smart=false Baseline: FIFO + first vehicle that fits, loading order.
// The Simulator sets router/fleet/now/log before calling these.
#pragma once
#include "Router.h"
#include "PackagePQ.h"
#include "Vehicle.h"
class Dispatcher {
public:
    bool smart = true, log = false, noFutureEvents = false;
    Router* router = NULL; Vehicle* fleet = NULL;
    int vehicleCount = 0, now = 0;
    PackagePQ pq;                // proposed pending packages, by score
    RouteList fifo;              // baseline pending packages, by arrival
    void logLine(const string& msg) const {
        if (log) cout << "[t=" << now << "] " << msg << "\n";
    }
    // Score rises with priority and waiting, falls as slack grows. The
    // part depending on "now" is equal for all, so the stored key keeps
    // the heap order correct between events.
    long long computeKey(Package* p) const {
        int dist = router->d(DEPOT, p->dest);
        return (long long)W_PRIORITY * p->priority - (long long)W_WAIT * p->arrival
             - p->deadline + (dist == INF ? 0 : dist);
    }
    void addPending(Package* p) {
        if (smart) { p->key = computeKey(p); pq.insert(p); }
        else fifo.insertEnd(p);
    }
    void removePending(Package* p) {
        if (smart) pq.removeAt(p->heapIndex); else fifo.removePackage(p->id);
    }
    int pendingCount() const { return smart ? pq.size() : fifo.size(); }
    void refreshPriorities() {                     // after a road change
        if (!smart) return;
        for (int i = 1; i <= pq.size(); i++) pq.at(i)->key = computeKey(pq.at(i));
        pq.buildHeap();
    }
    int lightestWaiting() const {                  // 0 = nothing waiting
        int best = 0;
        if (smart) {
            for (int i = 1; i <= pq.size(); i++) {
                Package* p = pq.at(i);
                if (router->d(DEPOT, p->dest) != INF && (!best || p->weight < best))
                    best = p->weight;
            }
        } else {
            for (Stop* s = fifo.first(); s; s = s->next)
                if (router->d(DEPOT, s->pkg->dest) != INF && (!best || s->pkg->weight < best))
                    best = s->pkg->weight;
        }
        return best;
    }
    string routeText(Vehicle& v) const {
        string text;
        for (Stop* s = v.route.first(); s; s = s->next) {
            if (!text.empty()) text += " ";
            text += s->pkg->id + "@" +
                    (s->plannedArrival < 0 ? string("?") : to_string(s->plannedArrival));
        }
        return text.empty() ? string("(empty)") : text;
    }
    void computePlan(Vehicle& v, int startNode, int startTime) {
        int node = startNode, time = startTime;
        for (Stop* s = v.route.first(); s; s = s->next) {
            int dist = router->d(node, s->pkg->dest);
            s->plannedArrival = dist == INF ? -1 : time + dist;
            if (dist != INF) time = s->plannedArrival + SERVICE_TIME;
            node = s->pkg->dest;
        }
    }
    // Proposed stop order, in two simple steps:
    //   Step 1: tight stops (urgent, or slack under 20) by deadline.
    //   Step 2: remaining stops by nearest next stop.
    // Baseline keeps loading order.
    void orderStops(Vehicle& v, int startNode, int startTime) {
        if (!smart || v.route.size() < 2) { computePlan(v, startNode, startTime); return; }
        Package* arr[200]; bool used[200] = {};
        int k = v.route.moveToArray(arr);
        // Step 1: collect tight stops, insertion-sort them by deadline.
        int tight[200]; int m = 0;
        for (int i = 0; i < k; i++) {
            int dist = router->d(startNode, arr[i]->dest);
            int slack = arr[i]->deadline - (startTime + dist);
            if (dist != INF && (arr[i]->priority == URGENT || slack < TIGHT_SLACK))
                tight[m++] = i;
        }
        for (int i = 1; i < m; i++) {
            int key = tight[i]; int j = i - 1;
            while (j >= 0 && arr[tight[j]]->deadline > arr[key]->deadline) {
                tight[j + 1] = tight[j]; j--;
            }
            tight[j + 1] = key;
        }
        int node = startNode;
        for (int i = 0; i < m; i++) {
            used[tight[i]] = true;
            v.route.insertEnd(arr[tight[i]]);
            node = arr[tight[i]]->dest;
        }
        // Step 2: nearest next stop, again and again (unreachable last,
        // because INF is the biggest distance).
        for (int picked = m; picked < k; picked++) {
            int best = -1;
            for (int i = 0; i < k; i++) {
                if (used[i]) continue;
                if (best == -1 || router->d(node, arr[i]->dest) <
                                      router->d(node, arr[best]->dest))
                    best = i;
            }
            used[best] = true;
            v.route.insertEnd(arr[best]);
            node = arr[best]->dest;
        }
        computePlan(v, startNode, startTime);
    }
    void loadPackage(Vehicle& v, Package* p) {
        if (v.route.isEmpty()) v.firstLoadTime = now;
        v.route.insertEnd(p); v.load += p->weight;
        p->status = ASSIGNED; p->vehicleId = v.id; p->reason = "";
    }
    void removeFromVehicle(Vehicle& v, Package* p) {
        if (v.route.removePackage(p->id)) v.load -= p->weight;
        p->vehicleId = "";
        if (v.route.isEmpty()) v.firstLoadTime = -1;
    }
    void unloadToPending(Vehicle& v, Package* p, const string& reason) {
        removeFromVehicle(v, p);
        p->status = PENDING; p->reason = reason;
        addPending(p);
    }
    // Proposed: vehicle with a planned stop closest to this package
    // (grouping). Baseline: first vehicle at the depot with room.
    int chooseVehicle(Package* p) const {
        int best = -1, bestNear = INF;
        for (int i = 0; i < vehicleCount; i++) {
            Vehicle& v = fleet[i];
            if (!v.canLoad(p->weight)) continue;
            if (!smart) return i;
            int near = router->d(DEPOT, p->dest);
            for (Stop* s = v.route.first(); s; s = s->next)
                near = min(near, router->d(s->pkg->dest, p->dest));
            if (near < bestNear || (near == bestNear && best >= 0 && v.load > fleet[best].load)) {
                best = i; bestNear = near;
            }
        }
        return best;
    }
    // Can this loaded package wait? Non-urgent with plenty of slack.
    bool canWait(Package* q) const {
        int dist = router->d(DEPOT, q->dest);
        return q->priority != URGENT && dist != INF &&
               q->deadline - now - dist > SWAP_SLACK;
    }
    // Urgent package, no room: bump lowest-score waiting-able packages
    // back to pending until it fits. First vehicle where this works.
    int makeRoom(Package* p) {
        for (int i = 0; i < vehicleCount; i++) {
            Vehicle& v = fleet[i];
            if (v.status != AT_DEPOT || v.capacity < p->weight) continue;
            int canFree = v.freeSpace();
            for (Stop* s = v.route.first(); s; s = s->next)
                if (canWait(s->pkg)) canFree += s->pkg->weight;
            if (canFree < p->weight) continue;     // this vehicle cannot help
            while (v.freeSpace() < p->weight) {
                Package* lowest = NULL;
                for (Stop* s = v.route.first(); s; s = s->next)
                    if (canWait(s->pkg) && (!lowest || s->pkg->key < lowest->key))
                        lowest = s->pkg;
                logLine("Swap: " + lowest->id + " waits so " + p->id + " can travel");
                unloadToPending(v, lowest, "bumped by urgent " + p->id);
            }
            return i;
        }
        return -1;
    }
    void assignPending() {
        RouteList waiting;       // skipped packages retry after this pass
        while (pendingCount() > 0) {
            Package* p = smart ? pq.extractMax() : fifo.removeFirst();
            if (router->d(DEPOT, p->dest) == INF) {
                p->status = UNREACHABLE;
                p->reason = "no open road to node " + to_string(p->dest);
                waiting.insertEnd(p);
                continue;
            }
            p->status = PENDING;
            int vi = chooseVehicle(p);
            if (vi == -1 && smart && p->priority == URGENT) vi = makeRoom(p);
            if (vi == -1) {
                bool anyAtDepot = false;
                for (int i = 0; i < vehicleCount; i++)
                    if (fleet[i].status == AT_DEPOT) anyAtDepot = true;
                p->reason = anyAtDepot ? "no vehicle at depot with enough free capacity"
                                       : "no vehicle at depot";
                waiting.insertEnd(p);
                continue;
            }
            loadPackage(fleet[vi], p);
            orderStops(fleet[vi], DEPOT, now);
            logLine(p->id + " -> " + fleet[vi].id + " | route " + routeText(fleet[vi]));
        }
        while (!waiting.isEmpty()) addPending(waiting.removeFirst());
    }
    string departureReason(Vehicle& v, int lightest) const {
        if (v.route.isEmpty()) return "";          // "" means keep waiting
        if (smart && v.load * 100 >= FILL_PERCENT * v.capacity) return "80% full";
        if (smart && v.hasUrgent()) return "urgent package on board";
        if (smart)
            for (Stop* s = v.route.first(); s; s = s->next)
                if (s->plannedArrival >= 0 && s->plannedArrival + 1 > s->pkg->deadline)
                    return "waiting would miss a deadline";
        if (!smart && v.load == v.capacity) return "completely full";
        if (v.firstLoadTime >= 0 && now - v.firstLoadTime >= MAX_HOLD)
            return "waited " + to_string(MAX_HOLD) + " minutes";
        if (lightest > 0 && lightest > v.freeSpace()) return "nothing pending fits";
        if (pendingCount() == 0 && noFutureEvents) return "no more packages expected";
        return "";
    }
    int onPriorityChange(Package* p) {             // vehicle index or -1
        if (smart && p->heapIndex >= 1) {
            p->key = computeKey(p); pq.updateKey(p);
            return -1;
        }
        for (int i = 0; i < vehicleCount; i++)
            if (fleet[i].id == p->vehicleId) {
                if (smart && fleet[i].status == AT_DEPOT)
                    orderStops(fleet[i], DEPOT, now);
                return i;
            }
        return -1;
    }
};
