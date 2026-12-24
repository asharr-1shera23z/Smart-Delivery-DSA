
// Metrics.h - Ashar (Module A)
// Performance measurement and strategy comparison

#pragma once
#include "Types.h"
#include <chrono>
#include <iomanip>

struct Metrics {

    int travel = 0;
    int delivered = 0;
    int late = 0;
    int undelivered = 0;
    int trips = 0;

    double utilSum = 0;

    long long replanMicros = 0;
    int replanCount = 0;

    int constraintChecks = 0;
    int constraintFailures = 0;

    chrono::steady_clock::time_point start;


    // Start measuring execution time
    void startTimer() {
        start = chrono::steady_clock::now();
    }


    // Stop timer and record replanning time
    void stopTimer() {

        auto end = chrono::steady_clock::now();

        auto duration = chrono::duration_cast<chrono::microseconds>(
            end - start
        );

        replanMicros += duration.count();
        replanCount++;
    }


    // Record a completed delivery
    void recordDelivery(Package* p) {

        delivered++;

        if (p->deliveredAt > p->deadline) {
            late++;
        }
    }


    // Calculate on-time delivery percentage
    double onTimePercent() const {

        if (delivered == 0) {
            return 0;
        }

        int onTime = delivered - late;

        return (100.0 * onTime) / delivered;
    }


    // Calculate average vehicle capacity utilisation
    double utilisation() const {

        if (trips == 0) {
            return 0;
        }

        return (100.0 * utilSum) / trips;
    }


    // Calculate average replanning time
    double avgMicros() const {

        if (replanCount == 0) {
            return 0;
        }

        return (double)replanMicros / replanCount;
    }


    // Count late and undelivered packages
    int delayed() const {

        return late + undelivered;
    }


    // Display comparison table headings
    static void printHeader() {

        cout << left << setw(16) << "Strategy";
        cout << right << setw(9) << "Travel";
        cout << setw(10) << "OnTime%";
        cout << setw(9) << "Util%";
        cout << setw(9) << "Delayed";
        cout << setw(9) << "Done";
        cout << setw(11) << "AvgReplan";
        cout << endl;
    }


    // Display results of one strategy
    void printRow(const string& name) const {

        cout << left << setw(16) << name;
        cout << right << setw(9) << travel;

        cout << fixed << setprecision(1);

        cout << setw(10) << onTimePercent();
        cout << setw(9) << utilisation();
        cout << setw(9) << delayed();
        cout << setw(9) << delivered;
        cout << setw(9) << avgMicros() << " us";

        cout << endl;

        cout.unsetf(ios::floatfield);
    }
};
