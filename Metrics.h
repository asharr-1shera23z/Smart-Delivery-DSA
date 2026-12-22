// Metrics.h - Ashar (Module A): the five numbers the project asks for.
#pragma once
#include "Types.h"
#include <chrono>
#include <iomanip>
struct Metrics {
    int travel = 0, delivered = 0, late = 0, undelivered = 0, trips = 0;
    double utilSum = 0;                  // sum of load/capacity at departure
    long long replanMicros = 0; int replanCount = 0;
    int constraintChecks = 0, constraintFailures = 0; chrono::steady_clock::time_point start;
    void startTimer() { start = chrono::steady_clock::now(); }
    void stopTimer() {
        replanMicros += chrono::duration_cast<chrono::microseconds>(
                            chrono::steady_clock::now() - start).count();
        replanCount++;
    }
    void recordDelivery(Package* p) { delivered++; if (p->deliveredAt > p->deadline) late++; }
    double onTimePercent() const { return delivered ? 100.0 * (delivered - late) / delivered : 0; }
    double utilisation() const { return trips ? 100.0 * utilSum / trips : 0; }
    double avgMicros() const { return replanCount ? (double)replanMicros / replanCount : 0; }
    int delayed() const { return late + undelivered; }
    static void printHeader() {
        cout << left << setw(16) << "Strategy" << right << setw(9) << "Travel"
             << setw(10) << "OnTime%" << setw(9) << "Util%" << setw(9) << "Delayed"
             << setw(9) << "Done" << setw(11) << "AvgReplan" << "\n";
    }
    void printRow(const string& name) const {
        cout << left << setw(16) << name << right << setw(9) << travel
             << setw(10) << fixed << setprecision(1) << onTimePercent()
             << setw(9) << utilisation() << setw(9) << delayed()
             << setw(9) << delivered << setw(9) << avgMicros() << " us\n";
        cout.unsetf(ios::floatfield);
    }
};
