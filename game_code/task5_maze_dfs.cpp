#include "core_relay.hpp"

#include <array>
#include <random>
#include <stack>
#include <string>
#include <vector>

using namespace std;

// Task 5: Seed Parsing & Iterative DFS Maze Carving

uint32_t CoreRelayGame::parseSeedInput() {
    if (!seedInputStr.empty()) {
        try {
            unsigned long parsed = stoul(seedInputStr);
            currentSeed = static_cast<uint32_t>(parsed > 0 ? parsed : 1);
        } catch (...) {
            currentSeed = 42;
        }
    }
    seedInputStr = to_string(currentSeed);
    return currentSeed;
}

MazeCarveResult CoreRelayGame::carveMazeDFS(int N, mt19937& rng) const {
    const int maxOdd = ((N - 2) % 2 != 0) ? (N - 2) : (N - 3);
    const int gridSide = (maxOdd + 1) / 2;
    const int targetRooms = gridSide * gridSide;
    const int targetPassages = targetRooms - 1;
    const int targetFloors = targetRooms + targetPassages;

    vector<vector<Terrain>> tiles(N, vector<Terrain>(N, Terrain::Wall));
    vector<vector<bool>> seen(N, vector<bool>(N, false));
    stack<Pos> dfsStack;

    auto openTile = [&](int r, int c) {
        tiles[r][c] = Terrain::Floor;
    };

    const Pos origin(1, 1);
    openTile(origin.r, origin.c);
    seen[origin.r][origin.c] = true;
    dfsStack.push(origin);

    int carvedRooms = 1;
    int carvedWalls = 0;

    constexpr array<int, 4> rowStep = {-2, 0, 2, 0};
    constexpr array<int, 4> colStep = {0, 2, 0, -2};

    while (!dfsStack.empty()) {
        const Pos currentCell = dfsStack.top();
        vector<int> openDirs;
        openDirs.reserve(4);

        for (int dir = 0; dir < 4; ++dir) {
            const int nextR = currentCell.r + rowStep[dir];
            const int nextC = currentCell.c + colStep[dir];
            const bool inRange = nextR >= 1 && nextR <= maxOdd && nextC >= 1 && nextC <= maxOdd;
            if (inRange && !seen[nextR][nextC]) {
                openDirs.push_back(dir);
            }
        }

        if (openDirs.empty()) {
            dfsStack.pop();
            continue;
        }

        uniform_int_distribution<size_t> pick(0, openDirs.size() - 1);
        const int chosenDir = openDirs[pick(rng)];

        const int nextR = currentCell.r + rowStep[chosenDir];
        const int nextC = currentCell.c + colStep[chosenDir];
        const int wallR = currentCell.r + rowStep[chosenDir] / 2;
        const int wallC = currentCell.c + colStep[chosenDir] / 2;

        openTile(wallR, wallC);
        openTile(nextR, nextC);
        seen[nextR][nextC] = true;
        ++carvedRooms;
        ++carvedWalls;
        dfsStack.push(Pos(nextR, nextC));
    }

    MazeCarveResult outcome;
    outcome.mazeLvl.rows = N;
    outcome.mazeLvl.cols = N;
    outcome.mazeLvl.grid = move(tiles);

    // Verify visited rooms, carved passages, and floor tiles reachable by BFS (Task 5)
    const vector<Pos> floodTiles = getReachableFloors(outcome.mazeLvl, origin, false);
    outcome.visitedRooms = carvedRooms;
    outcome.carvedPassages = carvedWalls;
    outcome.reachableFloors = static_cast<int>(floodTiles.size());
    outcome.valid = (carvedRooms == targetRooms) &&
                    (carvedWalls == targetPassages) &&
                    (outcome.reachableFloors == targetFloors);

    return outcome;
}