// Loader.h - Rubina (Module B): read the four text files of a dataset.
//   map.txt      NODES 10 / EDGES 12 / then "u v cost" per road
//   vehicles.txt "V1 100"            (id, capacity kg)
//   packages.txt "P1 2 35 1 40 0"    (id, dest, kg, priority, deadline, arrival)
//   events.txt   "5 BLOCK 2 3", "5 NEW P9 3 20 3 25", "15 PRIORITY P4 3",
//                "30 VDOWN V2", "60 VUP V2", "25 TRAFFIC 4 5 12",
//                "35 CANCEL P7", "40 OPEN 2 3"
// Package lines become NEW events at their arrival minute. All events
// are sorted by time with insertion sort (stable: at the same minute,
// events.txt lines run before package arrivals).
#pragma once
#include "Graph.h"
#include "Vehicle.h"
#include <fstream>
#include <sstream>

class Loader {
private:
    static string upper(string s) {
        for (int i = 0; i < (int)s.length(); i++) {
            if (s[i] >= 'a' && s[i] <= 'z') {
                s[i] = s[i] - 'a' + 'A';
            }
        }
        return s;
    }

    static bool skipLine(string line) {
        int i = 0;
        while (i < (int)line.length() && (line[i] == ' ' || line[i] == '\t')) {
            i++;
        }
        if (i >= (int)line.length() || line[i] == '#') {
            return true;
        }
        return false;
    }

public:
    // Parse "BLOCK 2 3" style text (without the minute) into an Event.
    static bool parseEventBody(string text, Event& e) {
        stringstream ss(text);
        if (!(ss >> e.type)) {
            return false;
        }
        e.type = upper(e.type);

        if (e.type == "NEW") {
            if (ss >> e.a >> e.x >> e.y >> e.z >> e.w) return true;
            return false;
        }
        if (e.type == "PRIORITY") {
            if (ss >> e.a >> e.x) return true;
            return false;
        }
        if (e.type == "CANCEL" || e.type == "VDOWN" || e.type == "VUP") {
            if (ss >> e.a) return true;
            return false;
        }
        if (e.type == "BLOCK" || e.type == "OPEN") {
            if (ss >> e.x >> e.y) return true;
            return false;
        }
        if (e.type == "TRAFFIC") {
            if (ss >> e.x >> e.y >> e.z) return true;
            return false;
        }
        return false;
    }

    static bool loadMap(string folder, Graph& graph) {
        ifstream in((folder + "/map.txt").c_str());
        if (!in.is_open()) {
            return false;
        }
        string word;
        int nodes = 0;
        int edges = 0;
        if (!(in >> word >> nodes >> word >> edges) || nodes <= 0 || nodes > MAX_NODES) {
            return false;
        }
        graph.init(nodes);
        for (int i = 0; i < edges; i++) {
            int u, v, cost;
            if (!(in >> u >> v >> cost)) {
                return false;
            }
            if (!graph.addEdge(u, v, cost)) {
                cout << "  REJECTED road " << u << "-" << v << " (invalid or duplicate)\n";
            }
        }
        return true;
    }

    static bool loadVehicles(string folder, Vehicle fleet[], int& count) {
        ifstream in((folder + "/vehicles.txt").c_str());
        if (!in.is_open()) {
            return false;
        }
        count = 0;
        string line;
        while (getline(in, line)) {
            if (skipLine(line)) continue;

            stringstream ss(line);
            string id;
            int capacity;
            if (!(ss >> id >> capacity) || capacity <= 0 || count >= MAX_VEHICLES) {
                cout << "  REJECTED vehicle line: " << line << "\n";
                continue;
            }

            bool duplicate = false;
            for (int i = 0; i < count; i++) {
                if (fleet[i].id == id) {
                    duplicate = true;
                }
            }
            if (duplicate) {
                cout << "  REJECTED duplicate vehicle " << id << "\n";
                continue;
            }

            fleet[count].id = id;
            fleet[count].capacity = capacity;
            count++;
        }
        return count > 0;
    }

    static bool loadEvents(string folder, Event events[], int& count) {
        count = 0;
        ifstream ev((folder + "/events.txt").c_str());
        if (!ev.is_open()) {
            return false;
        }
        string line;
        while (getline(ev, line)) {
            if (skipLine(line)) continue;

            stringstream ss(line);
            Event e;
            string rest;
            if (!(ss >> e.time) || !getline(ss, rest) || !parseEventBody(rest, e)) {
                cout << "  REJECTED event line: " << line << "\n";
                continue;
            }
            if (count < MAX_EVENTS) {
                events[count++] = e;
            }
        }

        ifstream pk((folder + "/packages.txt").c_str());
        if (!pk.is_open()) {
            return false;
        }
        while (getline(pk, line)) {
            if (skipLine(line)) continue;

            stringstream ss(line);
            Event e;
            e.type = "NEW";
            int arrival;
            if (!(ss >> e.a >> e.x >> e.y >> e.z >> e.w >> arrival)) {
                cout << "  REJECTED package line: " << line << "\n";
                continue;
            }
            e.time = arrival;
            if (count < MAX_EVENTS) {
                events[count++] = e;
            }
        }

        sortEvents(events, 0, count);
        return true;
    }

    // Insertion sort by time (stable: equal times keep file order).
    static void sortEvents(Event events[], int from, int count) {
        for (int i = from + 1; i < count; i++) {
            Event key = events[i];
            int j = i - 1;
            while (j >= from && events[j].time > key.time) {
                events[j + 1] = events[j];
                j--;
            }
            events[j + 1] = key;
        }
    }
};
