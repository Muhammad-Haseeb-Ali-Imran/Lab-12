#include "core_relay.hpp"

#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace std;

// Task 6: Seeded Objective Placement & Instructor Replay Validation
bool CoreRelayGame::generateSeededLevel(uint32_t seed, int gridSize, bool forceReject) {
    currentSeed = seed;
    seedInputStr = to_string(seed);

    const int N = clamp(gridSize, 5, 13);
    selectedGridSize = N;

    // Reuse a single mt19937 instance across all generation attempts (Task 5)
    mt19937 rng(seed);
    const int maxOddCoord = ((N - 2) % 2 == 1) ? (N - 2) : (N - 3);

    auto toRelayCells = [](const vector<Pos>& positions, size_t startIdx = 0) {
        vector<relay::Cell> cells;
        cells.reserve(positions.size() > startIdx ? positions.size() - startIdx : 0);
        for (size_t i = startIdx; i < positions.size(); ++i) {
            cells.push_back(relay::Cell{positions[i].r, positions[i].c});
        }
        return cells;
    };

    auto buildTerrainGrid = [N](const vector<vector<Terrain>>& grid) {
        vector<string> rows(N, string(N, '#'));
        for (int r = 0; r < N; ++r) {
            for (int c = 0; c < N; ++c) {
                if (grid[r][c] != Terrain::Wall) {
                    rows[r][c] = '.';
                }
            }
        }
        return rows;
    };

    for (int attempt = 1; attempt <= 100; ++attempt) {
        if (forceReject) continue;

        // Task 5: Carve maze with iterative DFS and verify connectivity
        MazeCarveResult carved = carveMazeDFS(N, rng);
        if (!carved.valid) continue;

        const LevelState& mazeLvl = carved.mazeLvl;
        const auto& grid = mazeLvl.grid;

        vector<Pos> rooms;
        for (int r = 1; r <= maxOddCoord; r += 2) {
            for (int c = 1; c <= maxOddCoord; c += 2) {
                if (grid[r][c] == Terrain::Floor) {
                    rooms.emplace_back(r, c);
                }
            }
        }
        if (rooms.empty()) continue;

        // Task 6: Choose random carved room for Runner and find farthest tile (tie-break: row, col)
        uniform_int_distribution<int> roomDist(0, static_cast<int>(rooms.size()) - 1);
        const Pos runnerStart = rooms[roomDist(rng)];

        int maxDist = -1;
        vector<Pos> bestRoute;

        for (int r = 0; r < N; ++r) {
            for (int c = 0; c < N; ++c) {
                const Pos target(r, c);
                if (grid[r][c] != Terrain::Floor) continue;
                const vector<Pos> path = findPath(mazeLvl, runnerStart, target);
                const int dist = (runnerStart == target) ? 0 : static_cast<int>(path.size());
                if (dist > maxDist) {
                    maxDist = dist;
                    bestRoute.clear();
                    bestRoute.push_back(runnerStart);
                    bestRoute.insert(bestRoute.end(), path.begin(), path.end());
                }
            }
        }

        if (bestRoute.size() < 2) continue;
        const Pos parkTile = bestRoute.back();
        bestRoute.pop_back();
        const Pos exitTile = bestRoute.back();

        const int L = static_cast<int>(bestRoute.size()) - 1;
        if (L < 4) continue;

        const Pos gateTile = bestRoute[L / 2];
        const Pos coreTile = bestRoute[(L / 2) + 1];

        LevelState gateCheckLvl = mazeLvl;
        gateCheckLvl.gatePos = gateTile;
        gateCheckLvl.grid[gateTile.r][gateTile.c] = Terrain::Gate;
        gateCheckLvl.gateOpen = false;

        // Confirm core is unreachable when gate is blocked
        if (!findPath(gateCheckLvl, runnerStart, coreTile, true, true).empty()) continue;

        // Collect reachable floor cells with gate blocked and pass to relay::supportPlacements
        const vector<Pos> reachableClosed = getReachableFloors(gateCheckLvl, runnerStart, true);
        vector<relay::Cell> reachableCells;
        reachableCells.reserve(reachableClosed.size());
        for (const Pos p : reachableClosed) {
            if (p != parkTile) {
                reachableCells.push_back(relay::Cell{p.r, p.c});
            }
        }

        const vector<relay::Cell> runnerRouteCells = toRelayCells(bestRoute);
        const vector<relay::SupportPlacement> placements =
            relay::supportPlacements(reachableCells, runnerRouteCells);
        const vector<string> terrainStrs = buildTerrainGrid(grid);

        // Prepare ReplayHooks using a separate simulation instance
        CoreRelayGame trialSim(false);
        relay::ReplayHooks hooks;
        hooks.start = [&](const relay::Level& lvl, const relay::Plans& plans) {
            trialSim.loadRelayLevelAndPlans(lvl, plans);
        };
        hooks.step = [&]() -> relay::ReplayResult {
            trialSim.stepTick(false);
            if (trialSim.status == SimStatus::Won) return relay::ReplayResult::Delivered;
            if (trialSim.status == SimStatus::Failed) return relay::ReplayResult::Failed;
            return relay::ReplayResult::Running;
        };

        // Try returned placements in order and validate via relay::validateReplay
        for (const auto& sp : placements) {
            const Pos engStart(sp.engineer.row, sp.engineer.col);
            const Pos plateTile(sp.plate.row, sp.plate.col);
            const Pos scoutStart(sp.scout.row, sp.scout.col);
            const Pos switchTile(sp.switchTile.row, sp.switchTile.col);

            const vector<Pos> engPath = findPath(gateCheckLvl, engStart, plateTile, true, true);
            const vector<Pos> scoutPath = findPath(gateCheckLvl, scoutStart, switchTile, true, true);
            if (engPath.empty() || scoutPath.empty()) continue;

            const relay::Level rCand{
                terrainStrs,
                sp.engineer,
                sp.scout,
                relay::Cell{runnerStart.r, runnerStart.c},
                sp.plate,
                relay::Cell{gateTile.r, gateTile.c},
                sp.switchTile,
                relay::Cell{coreTile.r, coreTile.c},
                relay::Cell{exitTile.r, exitTile.c},
                relay::Cell{parkTile.r, parkTile.c}
            };

            relay::Plans directRoutes;
            directRoutes.engineer = toRelayCells(engPath);
            directRoutes.scout = toRelayCells(scoutPath);
            directRoutes.runner = toRelayCells(bestRoute, 1);

            const auto win = relay::validateReplay(rCand, directRoutes, hooks);
            if (win.has_value() && win->deliveryTick <= relay::tickLimit) {
                acceptedAttempt = attempt;
                maxTicks = relay::tickLimit;
                initialLevel = fromRelayLevel(rCand);
                resetSimulation(false);
                genFailedLast = false;
                genStatusMsg = "Maze " + to_string(N) + "x" + to_string(N) +
                               " | Seed " + to_string(seed) +
                               " | Attempt #" + to_string(attempt) +
                               " (Win T" + to_string(win->deliveryTick) + ")";
                cout << "[Generator] " << genStatusMsg
                     << " | Rooms=" << carved.visitedRooms
                     << " Passages=" << carved.carvedPassages
                     << " Floors=" << carved.reachableFloors << "\n";
                return true;
            }
        }
    }

    genFailedLast = true;
    genStatusMsg = "Exhausted 100 attempts (Seed " + to_string(seed) + ") - Fixed Map available";
    cout << "[Generator] " << genStatusMsg << "\n";
    return false;
}