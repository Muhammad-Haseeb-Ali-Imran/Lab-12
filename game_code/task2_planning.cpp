#include "core_relay.hpp"

#include <array>
#include <queue>
#include <utility>
#include <vector>

using namespace std;

namespace {
Command makeMoveCmd(Pos target) {
    return Command(CmdType::Move, target);
}

Command makeWaitCmd() {
    return Command(CmdType::Wait, Pos(-1, -1));
}
} // namespace

// Load a relay::Level and relay::Plans into this simulation instance (for ReplayHooks)
void CoreRelayGame::loadRelayLevelAndPlans(const relay::Level& rLvl, const relay::Plans& rPlans) {
    initialLevel = fromRelayLevel(rLvl);
    maxTicks = relay::tickLimit;

    auto convertCmds = [](const vector<relay::Plans::Command>& src) {
        vector<Command> out;
        out.reserve(src.size());
        for (const auto& c : src) {
            out.push_back(c.has_value() ? makeMoveCmd(Pos(c->row, c->col)) : makeWaitCmd());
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
    const auto& plan = initialLevel.robots[robotIdx].editablePlan;
    for (auto it = plan.rbegin(); it != plan.rend(); ++it) {
        if (it->type == CmdType::Move) {
            return it->target;
        }
    }
    return initialLevel.robots[robotIdx].startPos;
}

bool CoreRelayGame::appendWaypoint(int robotIdx, Pos goal) {
    if (status != SimStatus::Planning) return false;

    Pos start = getPlannedEndpoint(robotIdx);
    if (start == goal) return false;

    vector<Pos> route = findPath(initialLevel, start, goal, false, true);
    if (route.empty()) return false;

    auto& plan = initialLevel.robots[robotIdx].editablePlan;
    plan.reserve(plan.size() + route.size());
    for (Pos step : route) {
        plan.push_back(makeMoveCmd(step));
    }
    current.robots[robotIdx].editablePlan = plan;
    return true;
}

void CoreRelayGame::appendWait(int robotIdx) {
    if (status != SimStatus::Planning) return;

    auto& plan = initialLevel.robots[robotIdx].editablePlan;
    plan.push_back(makeWaitCmd());
    current.robots[robotIdx].editablePlan = plan;
}

void CoreRelayGame::clearPlan(int robotIdx) {
    if (status != SimStatus::Planning) return;

    initialLevel.robots[robotIdx].editablePlan.clear();
    current.robots[robotIdx].editablePlan.clear();
}

void CoreRelayGame::buildExecutionQueues() {
    for (int i = 0; i < 3; ++i) {
        const auto& plan = initialLevel.robots[i].editablePlan;
        current.robots[i].execQueue = queue<Command>(plan.begin(), plan.end());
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

    if (preservePlans) {
        for (int i = 0; i < 3; ++i) {
            initialLevel.robots[i].editablePlan = savedPlans[i];
            current.robots[i].editablePlan = savedPlans[i];
        }
    } else {
        for (int i = 0; i < 3; ++i) {
            initialLevel.robots[i].editablePlan.clear();
            current.robots[i].editablePlan.clear();
        }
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