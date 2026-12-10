#include "core_relay.hpp"

#include <iostream>
#include <string>

using namespace std;

// Task 3: Simulation Tick Execution

void CoreRelayGame::addLog(int t, const string& msg, bool blocked, Pos bTile) {
    logs.push_back(EventLog(t, msg, blocked, bTile));
    if (blocked) {
        lastBlockedTile = bTile;
        lastBlockedReason = msg;
    }
}

void CoreRelayGame::printTickStateSummary() const {
    string coreState = current.coreCollected
                           ? ("Carried by Runner at " + posToCoord(current.robots[2].pos))
                           : ("At " + posToCoord(current.corePos));
    cout << "  State -> E:" << posToCoord(current.robots[0].pos)
         << " S:" << posToCoord(current.robots[1].pos)
         << " R:" << posToCoord(current.robots[2].pos)
         << " | Cart:" << posToCoord(current.cartPos) << (current.cartFrozen ? "(Frozen)" : "(Moving)")
         << " | Gate:" << (current.gateOpen ? "OPEN" : "CLOSED")
         << " | Core:" << coreState << "\n";
}

void CoreRelayGame::stepTick(bool printConsole) {
    if (status == SimStatus::Won || status == SimStatus::Failed) return;
    if (tick == 0) {
        buildExecutionQueues();
    }

    tick++;
    lastBlockedTile = Pos(-1, -1);
    lastBlockedReason.clear();

    if (printConsole) {
        cout << "=== Tick " << tick << " ===\n";
    }

    for (int i = 0; i < 3; ++i) {
        Robot& rob = current.robots[i];
        if (rob.execQueue.empty()) {
            string msg = rob.name + " at " + posToCoord(rob.pos) + " | Empty queue (stays)";
            addLog(tick, msg);
            if (printConsole) cout << "  " << msg << "\n";
            continue;
        }

        Command cmd = rob.execQueue.front();
        if (cmd.type == CmdType::Wait) {
            rob.execQueue.pop();
            string msg = rob.name + " at " + posToCoord(rob.pos) + " | Wait";
            addLog(tick, msg);
            if (printConsole) cout << "  " << msg << "\n";
            continue;
        }

        Pos target = cmd.target;
        string blockReason;

        if (target.r < 0 || target.r >= current.rows || target.c < 0 || target.c >= current.cols) {
            blockReason = "out of bounds";
        } else if (current.grid[target.r][target.c] == Terrain::Wall) {
            blockReason = "wall";
        } else if (current.grid[target.r][target.c] == Terrain::Gate && !current.gateOpen) {
            blockReason = "closed gate";
        } else if (isOccupied(current, target, i)) {
            if (current.cartPos == target) blockReason = "occupied by cart";
            else blockReason = "occupied by robot";
        }

        if (!blockReason.empty()) {
            string msg = rob.name + " at " + posToCoord(rob.pos) + " | " + posToCoord(target) +
                         " blocked by " + blockReason + " | Move retained";
            addLog(tick, msg, true, target);
            if (printConsole) cout << "  " << msg << "\n";
            continue;
        }

        Pos prevPos = rob.pos;
        rob.pos = target;
        rob.execQueue.pop();
        string effectNote;

        if (rob.id == RobotId::Engineer) {
            if (rob.pos == current.platePos) {
                current.gateOpen = true;
                effectNote = " (opened gate)";
            } else if (prevPos == current.platePos && rob.pos != current.platePos) {
                current.gateOpen = false;
                effectNote = " (closed gate)";
            }
        }

        if (rob.id == RobotId::Scout) {
            if (rob.pos == current.switchPos && !current.cartFrozen) {
                current.cartFrozen = true;
                effectNote = " (froze cart at " + posToCoord(current.cartPos) + ")";
            }
        }

        if (rob.id == RobotId::Runner) {
            if (!current.coreCollected && rob.pos == current.corePos) {
                current.coreCollected = true;
                effectNote = " (collected core!)";
            }
            if (current.coreCollected && rob.pos == current.exitPos) {
                string msg = rob.name + " moved " + posToCoord(prevPos) + " -> " + posToCoord(rob.pos) +
                             " (delivered core! WIN)";
                addLog(tick, msg);
                status = SimStatus::Won;
                outcomeReason = "Victory on Tick " + to_string(tick) + "!";
                if (printConsole) {
                    cout << "  " << msg << "\n";
                    printTickStateSummary();
                    cout << "RESULT: WIN on Tick " << tick << "\n\n";
                }
                return;
            }
        }

        string msg = rob.name + " moved " + posToCoord(prevPos) + " -> " + posToCoord(rob.pos) + effectNote;
        addLog(tick, msg);
        if (printConsole) cout << "  " << msg << "\n";
    }

    if (!current.cartFrozen) {
        Pos otherEnd = (current.cartPos == current.cartParkPos) ? current.exitPos : current.cartParkPos;
        if (!isOccupied(current, otherEnd, -1)) {
            Pos oldCart = current.cartPos;
            current.cartPos = otherEnd;
            string msg = "Cart moved " + posToCoord(oldCart) + " -> " + posToCoord(current.cartPos);
            addLog(tick, msg);
            if (printConsole) cout << "  " << msg << "\n";
        } else {
            string msg = "Cart stayed at " + posToCoord(current.cartPos) + " (destination occupied)";
            addLog(tick, msg);
            if (printConsole) cout << "  " << msg << "\n";
        }
    }

    if (printConsole) {
        printTickStateSummary();
    }

    if (tick >= maxTicks && status != SimStatus::Won) {
        status = SimStatus::Failed;
        outcomeReason = "Timeout: Core not delivered by Tick " + to_string(maxTicks) + ".";
        addLog(tick, outcomeReason, true, current.exitPos);
        if (printConsole) {
            cout << "RESULT: FAILURE (" << outcomeReason << ")\n\n";
        }
    }
}
