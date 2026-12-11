#include "core_relay.hpp"

#include <iostream>

using namespace std;

// Console Verification Suite (Tasks 4, 5, 6)
void runConsoleVerification() {
    cout << "\n======================================================\n";
    cout << "TASK 4, 5 & 6 CONSOLE VERIFICATION TRACES\n";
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
    {
        cout << "\n--- 7. Tasks 5 & 6: Seeded Generation, Determinism & Exhaustion ---\n";
        CoreRelayGame g1(false);
        CoreRelayGame g2(false);
        g1.generateSeededLevel(42, 7, false);
        g2.generateSeededLevel(42, 7, false);
        bool identical = (g1.initialLevel.robots[0].startPos == g2.initialLevel.robots[0].startPos &&
                          g1.initialLevel.robots[1].startPos == g2.initialLevel.robots[1].startPos &&
                          g1.initialLevel.robots[2].startPos == g2.initialLevel.robots[2].startPos &&
                          g1.initialLevel.platePos == g2.initialLevel.platePos &&
                          g1.initialLevel.gatePos == g2.initialLevel.gatePos &&
                          g1.initialLevel.switchPos == g2.initialLevel.switchPos &&
                          g1.initialLevel.corePos == g2.initialLevel.corePos &&
                          g1.initialLevel.exitPos == g2.initialLevel.exitPos);
        cout << "Determinism check (Seed 42 generated twice): " << (identical ? "IDENTICAL" : "DIFFERENT") << "\n";
        g1.generateSeededLevel(42, 7, true);
    }
}
