#include "core_relay.hpp"

#include <algorithm>
#include <cctype>
#include <queue>

using namespace std;

// Coordinate formatting helpers (e.g., [2][0] -> "A3")
string posToCoord(Pos p) {
    if (p.r < 0 || p.c < 0) return "--";
    char colChar = static_cast<char>('A' + p.c);
    return string(1, colChar) + to_string(p.r + 1);
}

Pos coordToPos(const string& s) {
    if (s.size() < 2) return Pos(-1, -1);
    int c = toupper(static_cast<unsigned char>(s[0])) - 'A';
    int r = stoi(s.substr(1)) - 1;
    return Pos(r, c);
}

CoreRelayGame::CoreRelayGame(bool openMenu)
    : tick(0),
      maxTicks(relay::tickLimit),
      status(SimStatus::Planning),
      selectedRobot(2),
      stepTimer(0.0f),
      lastBlockedTile(-1, -1),
      inMenu(openMenu),
      selectedGridSize(7),
      currentSeed(42),
      seedInputStr("42"),
      editingSeed(false),
      acceptedAttempt(0),
      genStatusMsg("Fixed Training Map (5x5)"),
      genFailedLast(false) {
    loadFixedMap();
}

// Convert instructor's relay::Level into internal LevelState
LevelState CoreRelayGame::fromRelayLevel(const relay::Level& rLvl) {
    LevelState lvl;
    lvl.rows = static_cast<int>(rLvl.terrain.size());
    lvl.cols = lvl.rows > 0 ? static_cast<int>(rLvl.terrain[0].size()) : 0;
    lvl.grid.assign(lvl.rows, vector<Terrain>(lvl.cols, Terrain::Wall));

    for (int r = 0; r < lvl.rows; ++r) {
        for (int c = 0; c < lvl.cols; ++c) {
            lvl.grid[r][c] = (rLvl.terrain[r][c] == '.') ? Terrain::Floor : Terrain::Wall;
        }
    }

    lvl.platePos = Pos(rLvl.plate.row, rLvl.plate.col);
    lvl.grid[lvl.platePos.r][lvl.platePos.c] = Terrain::Plate;

    lvl.gatePos = Pos(rLvl.gate.row, rLvl.gate.col);
    lvl.grid[lvl.gatePos.r][lvl.gatePos.c] = Terrain::Gate;

    lvl.switchPos = Pos(rLvl.switchTile.row, rLvl.switchTile.col);
    lvl.grid[lvl.switchPos.r][lvl.switchPos.c] = Terrain::Switch;

    lvl.exitPos = Pos(rLvl.exit.row, rLvl.exit.col);
    lvl.grid[lvl.exitPos.r][lvl.exitPos.c] = Terrain::Exit;

    lvl.initCorePos = Pos(rLvl.core.row, rLvl.core.col);
    lvl.corePos = lvl.initCorePos;
    lvl.coreCollected = false;

    lvl.cartParkPos = Pos(rLvl.cartParking.row, rLvl.cartParking.col);
    lvl.cartPos = lvl.cartParkPos;
    lvl.cartFrozen = false;

    Pos engPos(rLvl.engineer.row, rLvl.engineer.col);
    Pos scoutPos(rLvl.scout.row, rLvl.scout.col);
    Pos runnerPos(rLvl.runner.row, rLvl.runner.col);

    lvl.robots[0] = Robot(RobotId::Engineer, "Engineer", 'E', Color{56, 189, 248, 255}, engPos, engPos);
    lvl.robots[1] = Robot(RobotId::Scout, "Scout", 'S', Color{251, 146, 60, 255}, scoutPos, scoutPos);
    lvl.robots[2] = Robot(RobotId::Runner, "Runner", 'R', Color{52, 211, 153, 255}, runnerPos, runnerPos);

    lvl.gateOpen = (lvl.robots[0].pos == lvl.platePos);
    return lvl;
}

bool CoreRelayGame::isOccupied(const LevelState& lvl, Pos p, int ignoreRobotIdx) const {
    for (int i = 0; i < 3; ++i) {
        if (i == ignoreRobotIdx) continue;
        if (lvl.robots[i].pos == p) return true;
    }
    if (lvl.cartPos == p) return true;
    return false;
}

// Task 1: BFS Pathfinding (Order: Up, Right, Down, Left)
vector<Pos> CoreRelayGame::findPath(const LevelState& lvl, Pos start, Pos goal,
                                    bool blockClosedGate, bool ignoreOccupants) const {
    if (goal.r < 0 || goal.r >= lvl.rows || goal.c < 0 || goal.c >= lvl.cols) return {};
    if (lvl.grid[goal.r][goal.c] == Terrain::Wall) return {};
    if (blockClosedGate && !lvl.gateOpen && lvl.grid[goal.r][goal.c] == Terrain::Gate) return {};
    if (start == goal) return {};

    vector<vector<bool>> visited(lvl.rows, vector<bool>(lvl.cols, false));
    vector<vector<Pos>> parent(lvl.rows, vector<Pos>(lvl.cols, Pos(-1, -1)));
    queue<Pos> q;

    visited[start.r][start.c] = true;
    q.push(start);

    const int dr[4] = {-1, 0, 1, 0};
    const int dc[4] = {0, 1, 0, -1};

    bool found = false;
    while (!q.empty()) {
        Pos cur = q.front();
        q.pop();

        if (cur == goal) {
            found = true;
            break;
        }

        for (int i = 0; i < 4; ++i) {
            int nr = cur.r + dr[i];
            int nc = cur.c + dc[i];
            if (nr < 0 || nr >= lvl.rows || nc < 0 || nc >= lvl.cols) continue;
            if (visited[nr][nc]) continue;
            if (lvl.grid[nr][nc] == Terrain::Wall) continue;
            if (blockClosedGate && !lvl.gateOpen && lvl.grid[nr][nc] == Terrain::Gate) continue;

            if (!ignoreOccupants && isOccupied(lvl, Pos(nr, nc), -1)) continue;

            visited[nr][nc] = true;
            parent[nr][nc] = cur;
            q.push(Pos(nr, nc));
        }
    }

    if (!found) return {};

    vector<Pos> path;
    Pos curr = goal;
    while (curr != start) {
        path.push_back(curr);
        curr = parent[curr.r][curr.c];
    }
    reverse(path.begin(), path.end());
    return path;
}

// Collect all floor positions reachable from start via BFS (Order: Up, Right, Down, Left)
vector<Pos> CoreRelayGame::getReachableFloors(const LevelState& lvl, Pos start, bool blockClosedGate) const {
    vector<Pos> reachable;
    if (start.r < 0 || start.r >= lvl.rows || start.c < 0 || start.c >= lvl.cols) return reachable;
    if (lvl.grid[start.r][start.c] == Terrain::Wall) return reachable;

    vector<vector<bool>> visited(lvl.rows, vector<bool>(lvl.cols, false));
    queue<Pos> q;
    visited[start.r][start.c] = true;
    q.push(start);

    const int dr[4] = {-1, 0, 1, 0};
    const int dc[4] = {0, 1, 0, -1};

    while (!q.empty()) {
        Pos cur = q.front();
        q.pop();
        reachable.push_back(cur);

        for (int i = 0; i < 4; ++i) {
            int nr = cur.r + dr[i];
            int nc = cur.c + dc[i];
            if (nr < 0 || nr >= lvl.rows || nc < 0 || nc >= lvl.cols) continue;
            if (visited[nr][nc]) continue;
            if (lvl.grid[nr][nc] == Terrain::Wall) continue;
            if (blockClosedGate && !lvl.gateOpen && lvl.grid[nr][nc] == Terrain::Gate) continue;

            visited[nr][nc] = true;
            q.push(Pos(nr, nc));
        }
    }
    return reachable;
}

// Fixed Training Map Setup using instructor's relay::trainingLevel()
void CoreRelayGame::loadFixedMap() {
    initialLevel = fromRelayLevel(relay::trainingLevel());
    current = initialLevel;
    maxTicks = relay::tickLimit;
    tick = 0;
    status = SimStatus::Planning;
    genStatusMsg = "Loaded Fixed Training Map (5x5)";
    genFailedLast = false;
}
