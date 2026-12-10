#include "core_relay.hpp"

#include <array>
#include <queue>
#include <utility>
#include <vector>

using namespace std;

// Load a relay::Level and relay::Plans into this simulation instance (for ReplayHooks)
void CoreRelayGame::loadRelayLevelAndPlans(const relay::Level& rLvl, const relay::Plans& rPlans) {
    initialLevel = fromRelayLevel(rLvl);
    maxTicks = relay::tickLimit;

    auto convertCmds = [](const vector<relay::Plans::Command>& src) {
        vector<Command> out;
        out.reserve(src.size());
        for (const auto& c : src) {
            if (c.has_value()) {
                out.push_back(Command(CmdType::Move, Pos(c->row, c->col)));
            } else {
                out.push_back(Command(CmdType::Wait, Pos(-1, -1)));
            }
        }
        return out;
    };

    initialLevel.robots[0].editablePlan = convertCmds(rPlans.engineer);
    initialLevel.robots[1].editablePlan = convertCmds(rPlans.scout);
    initialLevel.robots[2].editablePlan = convertCmds(rPlans.runner);
    resetSimulation(true);
}

void CoreRelayGame::loadReferencePlan() {
    loadRelayLevelAndPlans(relay::trainingLevel(), relay::trainingPlan());
    genStatusMsg = "Fixed Map - Reference Plan Loaded";
}

void CoreRelayGame::loadBrokenDemoPlan() {
    loadFixedMap();
    appendWaypoint(0, coordToPos("B2"));
    appendWaypoint(0, coordToPos("A2")); // Missing Engineer waits
    appendWaypoint(1, coordToPos("B4"));
    appendWaypoint(2, coordToPos("E3"));
    genStatusMsg = "Fixed Map - Broken Engineer Plan Loaded";
}

// Task 2: Editable Plans & Queue Building
Pos CoreRelayGame::getPlannedEndpoint(int robotIdx) const {
    Pos p = initialLevel.robots[robotIdx].startPos;
    for (const auto& cmd : initialLevel.robots[robotIdx].editablePlan) {
        if (cmd.type == CmdType::Move) p = cmd.target;
    }
    return p;
}

bool CoreRelayGame::appendWaypoint(int robotIdx, Pos goal) {
    if (status != SimStatus::Planning) return false;
    Pos start = getPlannedEndpoint(robotIdx);
    if (start == goal) return false;

    vector<Pos> route = findPath(initialLevel, start, goal, false, true);
    if (route.empty()) {
        return false;
    }
    for (Pos step : route) {
        initialLevel.robots[robotIdx].editablePlan.push_back(Command(CmdType::Move, step));
    }
    current.robots[robotIdx].editablePlan = initialLevel.robots[robotIdx].editablePlan;
    return true;
}

void CoreRelayGame::appendWait(int robotIdx) {
    if (status != SimStatus::Planning) return;
    initialLevel.robots[robotIdx].editablePlan.push_back(Command(CmdType::Wait, Pos(-1, -1)));
    current.robots[robotIdx].editablePlan = initialLevel.robots[robotIdx].editablePlan;
}

void CoreRelayGame::clearPlan(int robotIdx) {
    if (status != SimStatus::Planning) return;
    initialLevel.robots[robotIdx].editablePlan.clear();
    current.robots[robotIdx].editablePlan.clear();
}

void CoreRelayGame::buildExecutionQueues() {
    for (int i = 0; i < 3; ++i) {
        queue<Command> empty;
        swap(current.robots[i].execQueue, empty);
        for (const auto& cmd : initialLevel.robots[i].editablePlan) {
            current.robots[i].execQueue.push(cmd);
        }
    }
}

void CoreRelayGame::resetSimulation(bool preservePlans) {
    array<vector<Command>, 3> savedPlans;
    if (preservePlans) {
        for (int i = 0; i < 3; ++i) {
            savedPlans[i] = initialLevel.robots[i].editablePlan;
        }
    }
    current = initialLevel;
    for (int i = 0; i < 3; ++i) {
        current.robots[i].editablePlan = savedPlans[i];
        initialLevel.robots[i].editablePlan = savedPlans[i];
    }
    tick = 0;
    stepTimer = 0.0f;
    status = SimStatus::Planning;
    outcomeReason.clear();
    logs.clear();
    lastBlockedTile = Pos(-1, -1);
    lastBlockedReason.clear();
    buildExecutionQueues();
}
