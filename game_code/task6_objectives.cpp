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
    int N = max(5, min(13, gridSize));
    selectedGridSize = N;

    // Reuse a single mt19937 instance across all generation attempts (Task 5)
    mt19937 rng(seed);
    int maxOddCoord = ((N - 2) % 2 == 1) ? (N - 2) : (N - 3);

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
                    rooms.push_back(Pos(r, c));
                }
            }
        }
        if (rooms.empty()) continue;

        // Task 6: Choose random carved room for Runner and find farthest tile (tie-break: row, col)
        uniform_int_distribution<int> roomDist(0, static_cast<int>(rooms.size()) - 1);
        Pos runnerStart = rooms[roomDist(rng)];

        int maxDist = -1;
        vector<Pos> bestRoute;

        for (int r = 0; r < N; ++r) {
            for (int c = 0; c < N; ++c) {
                if (grid[r][c] != Terrain::Floor) continue;
                vector<Pos> path = findPath(mazeLvl, runnerStart, Pos(r, c));
                int dist = (runnerStart == Pos(r, c)) ? 0 : static_cast<int>(path.size());
                if (dist > maxDist) {
                    maxDist = dist;
                    bestRoute.clear();
                    bestRoute.push_back(runnerStart);
                    bestRoute.insert(bestRoute.end(), path.begin(), path.end());
                }
            }
        }

        if (bestRoute.size() < 2) continue;
        Pos parkTile = bestRoute.back();
        bestRoute.pop_back();
        Pos exitTile = bestRoute.back();

        int L = static_cast<int>(bestRoute.size()) - 1;
        if (L < 4) continue;

        Pos gateTile = bestRoute[L / 2];
        Pos coreTile = bestRoute[(L / 2) + 1];

        LevelState gateCheckLvl = mazeLvl;
        gateCheckLvl.gatePos = gateTile;
        gateCheckLvl.grid[gateTile.r][gateTile.c] = Terrain::Gate;
        gateCheckLvl.gateOpen = false;

        // Confirm core is unreachable when gate is blocked
        if (!findPath(gateCheckLvl, runnerStart, coreTile, true, true).empty()) continue;

        // Collect reachable floor cells with gate blocked and pass to relay::supportPlacements
        vector<Pos> reachableClosed = getReachableFloors(gateCheckLvl, runnerStart, true);
        vector<relay::Cell> reachableCells;
        for (Pos p : reachableClosed) {
            if (p == parkTile) continue; // Keep cart parking free
            reachableCells.push_back(relay::Cell{p.r, p.c});
        }

        vector<relay::Cell> runnerRouteCells;
        for (Pos p : bestRoute) {
            runnerRouteCells.push_back(relay::Cell{p.r, p.c});
        }

        vector<relay::SupportPlacement> placements =
            relay::supportPlacements(reachableCells, runnerRouteCells);

        // Build base relay::Level terrain strings
        vector<string> terrainStrs(N, string(N, '#'));
        for (int r = 0; r < N; ++r) {
            for (int c = 0; c < N; ++c) {
                if (grid[r][c] != Terrain::Wall) terrainStrs[r][c] = '.';
            }
        }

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
            Pos engStart(sp.engineer.row, sp.engineer.col);
            Pos plateTile(sp.plate.row, sp.plate.col);
            Pos scoutStart(sp.scout.row, sp.scout.col);
            Pos switchTile(sp.switchTile.row, sp.switchTile.col);

            vector<Pos> engPath = findPath(gateCheckLvl, engStart, plateTile, true, true);
            vector<Pos> scoutPath = findPath(gateCheckLvl, scoutStart, switchTile, true, true);
            if (engPath.empty() || scoutPath.empty()) continue;

            relay::Level rCand{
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
            for (Pos p : engPath) directRoutes.engineer.push_back(relay::Cell{p.r, p.c});
            for (Pos p : scoutPath) directRoutes.scout.push_back(relay::Cell{p.r, p.c});
            for (size_t k = 1; k < bestRoute.size(); ++k) {
                directRoutes.runner.push_back(relay::Cell{bestRoute[k].r, bestRoute[k].c});
            }

            auto win = relay::validateReplay(rCand, directRoutes, hooks);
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
