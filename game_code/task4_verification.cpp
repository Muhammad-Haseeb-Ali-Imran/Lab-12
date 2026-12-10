#include "core_relay.hpp"

#include <iostream>

using namespace std;

// Console Verification Suite (Task 4)
void runConsoleVerification() {
    cout << "\n======================================================\n";
    cout << "TASK 4 CONSOLE VERIFICATION TRACES\n";
    cout << "======================================================\n";

    auto setupSuccessfulPlan = [](CoreRelayGame& g) {
        g.loadFixedMap();
        g.appendWaypoint(0, coordToPos("B2"));
        g.appendWait(0);
        g.appendWait(0);
        g.appendWaypoint(0, coordToPos("A2"));
        g.appendWaypoint(1, coordToPos("B4"));
        g.appendWaypoint(2, coordToPos("E3"));
    };

    {
        cout << "\n--- 1. Task 4: Original Successful Plan ---\n";
        CoreRelayGame g(false);
        setupSuccessfulPlan(g);
        while (g.status != SimStatus::Won && g.status != SimStatus::Failed) g.stepTick(true);
    }
    {
        cout << "\n--- 2. Task 4: Broken Plan (No Engineer Waits: B2 -> A2) ---\n";
        CoreRelayGame g(false);
        g.loadFixedMap();
        g.appendWaypoint(0, coordToPos("B2"));
        g.appendWaypoint(0, coordToPos("A2"));
        g.appendWaypoint(1, coordToPos("B4"));
        g.appendWaypoint(2, coordToPos("E3"));
        while (g.status != SimStatus::Won && g.status != SimStatus::Failed) g.stepTick(true);
    }
    {
        cout << "\n--- 3. Task 4: Repaired Plan (Minimum 1 Engineer Wait: B2 -> Wait -> A2) ---\n";
        CoreRelayGame g(false);
        g.loadFixedMap();
        g.appendWaypoint(0, coordToPos("B2"));
        g.appendWait(0);
        g.appendWaypoint(0, coordToPos("A2"));
        g.appendWaypoint(1, coordToPos("B4"));
        g.appendWaypoint(2, coordToPos("E3"));
        while (g.status != SimStatus::Won && g.status != SimStatus::Failed) g.stepTick(true);
    }
    {
        cout << "\n--- 4. Additional Check: Clear Scout Plan ---\n";
        CoreRelayGame g(false);
        setupSuccessfulPlan(g);
        g.clearPlan(1);
        while (g.status != SimStatus::Won && g.status != SimStatus::Failed) g.stepTick(true);
    }
    {
        cout << "\n--- 5. Additional Check: Delay Scout by 1 Tick ---\n";
        CoreRelayGame g(false);
        setupSuccessfulPlan(g);
        g.clearPlan(1);
        g.appendWait(1);
        g.appendWaypoint(1, coordToPos("B4"));
        while (g.status != SimStatus::Won && g.status != SimStatus::Failed) g.stepTick(true);
    }
    {
        cout << "\n--- 6. Additional Check: Append Wall Waypoint C2 ---\n";
        CoreRelayGame g(false);
        setupSuccessfulPlan(g);
        size_t before = g.initialLevel.robots[2].editablePlan.size();
        bool ok = g.appendWaypoint(2, coordToPos("C2"));
        size_t after = g.initialLevel.robots[2].editablePlan.size();
        cout << "Append C2 accepted? " << (ok ? "YES" : "NO")
             << " | Runner plan length before=" << before << ", after=" << after << "\n";
    }
}
