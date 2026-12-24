// main.cpp - Shared file (lead: Ashar)
#include "Simulator.h"
#include <fstream>
#include <sstream>

string dataset = "data/scenario_cc";
Event manual[50];
int manualCount = 0;
Simulator* lastRun = NULL;

string ask(const string& prompt) {
    cout << prompt;
    string line;
    getline(cin, line);
    return line;
}

bool askYes(const string& prompt) {
    string answer = ask(prompt + " (y/n): ");
    return answer == "y" || answer == "Y";
}

// Rubina: dataset selection
void chooseDataset() {
    cout << "\n----------- SELECT DATASET -----------\n"
         << "1. Small (10 packages)\n"
         << "2. Medium (50 packages)\n"
         << "3. Large (250 packages)\n"
         << "4. Mandatory scenario (scenario_cc)\n"
         << "5. Custom folder\n";
    string c = ask("Choice: ");
    if (c == "1") {
        dataset = "data/small";
    } else if (c == "2") {
        dataset = "data/medium";
    } else if (c == "3") {
        dataset = "data/large";
    } else if (c == "4") {
        dataset = "data/scenario_cc";
    } else if (c == "5") {
        dataset = ask("Folder path: ");
    } else {
        cout << "Unknown choice.\n";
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

// Ashar: use a fresh simulator for each strategy
Simulator* runOnce(const string& folder, bool smart, bool showLog) {
    Simulator* sim = new Simulator();
    if (!sim->load(folder)) {
        cout << "Could not load " << folder << "\n";
        delete sim;
        return NULL;
    }
    for (int i = 0; i < manualCount; i++) {
        sim->addManualEvent(manual[i]);
    }
    sim->run(smart, showLog);
    return sim;
}

// Aleena: individual strategy execution
void singleRun(bool smart) {
    bool showLog = askYes("Show decision log?");
    Simulator* sim = runOnce(dataset, smart, showLog);
    if (!sim) {
        return;
    }
    cout << "\n---------------- STRATEGY RESULTS ----------------\n";
    Metrics::printHeader();
    sim->metrics.printRow(smart ? "Proposed" : "Baseline");
    sim->printReport();
    delete lastRun;
    lastRun = sim;
}

// Ashar: compare strategies and append results to CSV
void compare(const string& folder, bool showLog) {
    cout << "\n==============================================================\n"
         << "                     STRATEGY COMPARISON\n"
         << "Dataset: " << folder << "\n"
         << "==============================================================\n";
    Simulator* proposed = runOnce(folder, true, showLog);
    Simulator* baseline = runOnce(folder, false, showLog);
    if (proposed == NULL || baseline == NULL) {
        delete proposed;
        delete baseline;
        return;
    }
    cout << "\n---------------------- RESULTS ----------------------\n";
    Metrics::printHeader();
    proposed->metrics.printRow("Proposed");
    baseline->metrics.printRow("Baseline");

    ofstream csv("results/compare.csv", ios::app);
    Simulator* sims[2] = {proposed, baseline};
    const char* names[2] = {"Proposed", "Baseline"};
    for (int i = 0; csv && i < 2; i++) {
        const Metrics& m = sims[i]->metrics;
        csv << folder << "," << names[i] << "," << m.travel << ","
            << m.onTimePercent() << "," << m.utilisation() << ","
            << m.delayed() << "," << m.delivered << ","
            << m.avgMicros() << "\n";
    }
    delete proposed;
    delete baseline;
}

// Rubina: manual events and package search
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
    cout << "\n----------- PACKAGE DETAILS -----------\n"
         << "Package ID   : " << p->id << "\n"
         << "Destination  : Node " << p->dest << "\n"
         << "Weight       : " << p->weight << " kg\n"
         << "Priority     : " << p->priority << "\n"
         << "Arrival      : " << p->arrival << "\n"
         << "Deadline     : " << p->deadline << "\n"
         << "Status       : " << statusName(p->status) << "\n";
    if (p->deliveredAt >= 0) {
        cout << "Delivered at : " << p->deliveredAt << "\n"
             << "Vehicle      : " << p->vehicleId << "\n";
    }
    if (!p->reason.empty()) {
        cout << "Reason       : " << p->reason << "\n";
    }
    cout << "---------------------------------------\n";
}

int main() {
    while (true) {
        cout << "\n==============================================================\n"
             << "                    SMART DELIVERY SIMULATOR\n"
             << "==============================================================\n"
             << "Dataset: " << dataset << "\n\n"
             << "1. Choose dataset\n"
             << "2. Show map and vehicles\n"
             << "3. Run PROPOSED\n"
             << "4. Run BASELINE (FIFO)\n"
             << "5. Compare strategies\n"
             << "6. Mandatory scenario (both, with log)\n"
             << "7. Add manual event\n"
             << "8. Search package in last run\n"
             << "9. Compare small/medium/large\n"
             << "0. Exit\n"
             << "--------------------------------------------------------------\n";
        string choice = ask("Choice: ");
        if (choice == "0") {
            break;
        } else if (choice == "1") {
            chooseDataset();
        } else if (choice == "2") {
            Simulator preview;
            if (preview.load(dataset)) {
                preview.describe();
            } else {
                cout << "Could not load " << dataset << "\n";
            }
        } else if (choice == "3") {
            singleRun(true);
        } else if (choice == "4") {
            singleRun(false);
        } else if (choice == "5") {
            compare(dataset, askYes("Show decision log?"));
        } else if (choice == "6") {
            compare("data/scenario_cc", true);
        } else if (choice == "7") {
            addManualEvent();
        } else if (choice == "8") {
            searchPackage();
        } else if (choice == "9") {
            compare("data/small", false);
            compare("data/medium", false);
            compare("data/large", false);
        } else {
            cout << "Unknown choice.\n";
        }
        if (cin.eof()) {
            break;
        }
    }
    delete lastRun;
    return 0;
}
