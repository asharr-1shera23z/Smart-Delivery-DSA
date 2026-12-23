// main.cpp - GENERAL file (shared, lead: Ashar): console menu.
// Inside: Ashar = run/compare + results, Rubina = dataset choice,
// manual events and package search, Aleena = strategy run choices.
// Compile: g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o delivery
#include "Simulator.h"
#include <fstream>
string dataset = "data/scenario_cc"; Event manual[50]; int manualCount = 0;
Simulator* lastRun = NULL;      // kept so option 8 can search it
string ask(const string& prompt) {
    cout << prompt; string line;
    getline(cin, line); return line;
}
bool askYes(const string& prompt) {
    string a = ask(prompt + " (y/n): "); return a == "y" || a == "Y";
}
// Rubina: choose and preview a dataset.
void chooseDataset() {
    cout << "1 small (10)  2 medium (50)  3 large (250)  4 scenario_cc  5 custom folder\n";
    string c = ask("Choice: ");
    if (c == "1") { dataset = "data/small";
    } else if (c == "2") { dataset = "data/medium";
    } else if (c == "3") { dataset = "data/large";
    } else if (c == "4") { dataset = "data/scenario_cc";
    } else if (c == "5") { dataset = ask("Folder path: ");
    } else { cout << "Unknown choice.\n";
        return;
    }
    manualCount = 0;
    delete lastRun;
    lastRun = NULL;

    Simulator preview;
    if (preview.load(dataset)) {
        preview.describe();
    } else {
        cout << "Could not load " << dataset << " (run from the project folder).\n";
    }
}

// Ashar: fresh simulator every run, so both strategies see identical inputs.
Simulator* runOnce(const string& folder, bool smart, bool showLog) {
    Simulator* sim = new Simulator();
    if (!sim->load(folder)) {
        cout << "Could not load " << folder << "\n"; delete sim; return NULL;
    }
    for (int i = 0; i < manualCount; i++) sim->addManualEvent(manual[i]);
    sim->run(smart, showLog); return sim;
}
// Aleena: run one strategy and show its report.
void singleRun(bool smart) {
    bool showLog = askYes("Show decision log?"); Simulator* sim = runOnce(dataset, smart, showLog);
    if (!sim) return;
    Metrics::printHeader(); sim->metrics.printRow(smart ? "Proposed" : "Baseline");
    sim->printReport(); delete lastRun; lastRun = sim;
}
// Ashar: compare both strategies and save the CSV rows.
void compare(const string& folder, bool showLog) {
    cout << "\n== " << folder << " ==\n"; Simulator* a = runOnce(folder, true, showLog);
    Simulator* b = runOnce(folder, false, showLog);
    if (!a || !b) { delete a; delete b; return; }
    Metrics::printHeader(); a->metrics.printRow("Proposed"); b->metrics.printRow("Baseline");
    ofstream csv("results/compare.csv", ios::app);
    Simulator* sims[2] = {a, b}; const char* names[2] = {"Proposed", "Baseline"};
    for (int i = 0; csv && i < 2; i++)
        csv << folder << "," << names[i] << "," << sims[i]->metrics.travel << ","
            << sims[i]->metrics.onTimePercent() << "," << sims[i]->metrics.utilisation()
            << "," << sims[i]->metrics.delayed() << "," << sims[i]->metrics.delivered
            << "," << sims[i]->metrics.avgMicros() << "\n";
    delete a; delete b;
}
// Rubina: add a live event for the next runs (unseen-input demo)
void addManualEvent() {
    if (manualCount >= 50) {
        cout << "Manual event list is full.\n";
        return;
    }
    string line = ask("Event, e.g. '5 BLOCK 2 3' or '10 NEW P99 3 10 3 40': ");
    stringstream ss(line);
    Event e;
    string rest;
    if (!(ss >> e.time) || !getline(ss, rest) || !Loader::parseEventBody(rest, e)) {
        cout << "Could not parse that event.\n";
        return;
    }
    manual[manualCount] = e;
    manualCount++;
    cout << "Added. It will apply to the next runs of " << dataset << ".\n";
}

// Rubina: search a package by id in the last run.
void searchPackage() {
    if (lastRun == NULL) {
        cout << "Run option 3 or 4 first.\n";
        return;
    }
    string id = ask("Package id: ");
    Package* p = lastRun->findPackage(id);
    if (p == NULL) {
        cout << id << " not found in the last run.\n";
        return;
    }

    cout << p->id << " -> node " << p->dest << ", " << p->weight << "kg, priority "
         << p->priority << ", arrival " << p->arrival << ", deadline " << p->deadline
         << ", status " << statusName(p->status);
    if (p->deliveredAt >= 0) {
        cout << ", delivered at " << p->deliveredAt << " by " << p->vehicleId;
    }
    if (!p->reason.empty()) {
        cout << " | " << p->reason;
    }
    cout << "\n";
}

int main() {
    while (true) {
        cout << "\n===== SMART DELIVERY SIMULATOR =====  dataset: " << dataset << "\n"
             << "1 Choose dataset        2 Show map and vehicles\n"
             << "3 Run PROPOSED          4 Run BASELINE (FIFO)\n"
             << "5 Compare strategies    6 Mandatory scenario (both, with log)\n"
             << "7 Add manual event      8 Search package in last run\n"
             << "9 Compare small/medium/large   0 Exit\n";
        string choice = ask("Choice: "); if (choice == "0") break;
        else if (choice == "1") chooseDataset();
        else if (choice == "2") {
            Simulator preview;
            if (preview.load(dataset)) { preview.describe(); }
            else cout << "Could not load " << dataset << "\n";
        }
        else if (choice == "3") singleRun(true);
        else if (choice == "4") singleRun(false);
        else if (choice == "5") compare(dataset, askYes("Show decision log?"));
        else if (choice == "6") compare("data/scenario_cc", true);
        else if (choice == "7") addManualEvent();
        else if (choice == "8") searchPackage();
        else if (choice == "9") {
            compare("data/small", false); compare("data/medium", false);
            compare("data/large", false);
        }
        else cout << "Unknown choice.\n";
        if (cin.eof()) break;
    }
    delete lastRun; return 0;
}
