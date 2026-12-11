#include "core_relay.hpp"

#include <cmath>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace std;

static int runTaskCli(const string& flag) {
    if (flag == "--verify") {
        runConsoleVerification();
        return 0;
    }

    if (flag == "--task1") {
        cout << "=== Task 1: Level Loader & BFS Pathfinding ===\n";
        CoreRelayGame g(false);
        for (int i = 0; i < 3; ++i) {
            const Robot& r = g.current.robots[i];
            cout << "  " << r.name << " start: " << posToCoord(r.startPos) << "\n";
        }
        vector<Pos> engPath = g.findPath(g.current, g.current.robots[0].pos, g.current.platePos);
        vector<Pos> scoutPath = g.findPath(g.current, g.current.robots[1].pos, g.current.switchPos);
        vector<Pos> runPath = g.findPath(g.current, g.current.robots[2].pos, g.current.exitPos);
        auto printRoute = [](const char* label, const vector<Pos>& p) {
            cout << "  " << label << " (" << p.size() << " steps):";
            for (Pos step : p) cout << " " << posToCoord(step);
            cout << "\n";
        };
        printRoute("Engineer -> Plate", engPath);
        printRoute("Scout -> Switch", scoutPath);
        printRoute("Runner -> Exit", runPath);
        cout << "  Reachable floors (gate closed): "
             << g.getReachableFloors(g.current, g.current.robots[2].pos, true).size() << "\n";
        return 0;
    }

    if (flag == "--task2") {
        cout << "=== Task 2: Editable Plans & Execution Queues ===\n";
        CoreRelayGame g(false);
        g.appendWaypoint(0, coordToPos("B2"));
        g.appendWait(0);
        g.appendWaypoint(0, coordToPos("A2"));
        g.appendWaypoint(1, coordToPos("B4"));
        g.appendWaypoint(2, coordToPos("E3"));
        g.buildExecutionQueues();
        for (int i = 0; i < 3; ++i) {
            cout << "  " << g.current.robots[i].name
                 << " | endpoint=" << posToCoord(g.getPlannedEndpoint(i))
                 << " | queueSize=" << g.current.robots[i].execQueue.size() << "\n";
        }
        g.clearPlan(1);
        cout << "  After clearPlan(Scout): planSize=" << g.initialLevel.robots[1].editablePlan.size() << "\n";
        return 0;
    }

    if (flag == "--task3") {
        cout << "=== Task 3: Simulation Tick Engine ===\n";
        CoreRelayGame g(false);
        g.loadReferencePlan();
        while (g.status != SimStatus::Won && g.status != SimStatus::Failed) {
            g.stepTick(true);
        }
        cout << "Final status: " << g.outcomeReason << "\n";
        return 0;
    }

    if (flag == "--task4") {
        runConsoleVerification();
        return 0;
    }

    if (flag == "--task5") {
        cout << "=== Task 5: Iterative DFS Maze Generator (7x7, Seed 42) ===\n";
        CoreRelayGame g(false);
        mt19937 rng(42);
        MazeCarveResult res = g.carveMazeDFS(7, rng);
        cout << "  Valid=" << (res.valid ? "YES" : "NO")
             << " | Rooms=" << res.visitedRooms
             << " | Passages=" << res.carvedPassages
             << " | ReachableFloors=" << res.reachableFloors << "\n";
        for (int r = 0; r < res.mazeLvl.rows; ++r) {
            cout << "  ";
            for (int c = 0; c < res.mazeLvl.cols; ++c) {
                cout << (res.mazeLvl.grid[r][c] == Terrain::Wall ? '#' : '.');
            }
            cout << "\n";
        }
        return 0;
    }

    if (flag == "--task6") {
        cout << "=== Task 6: Objective Placement & Replay Validation ===\n";
        CoreRelayGame g1(false), g2(false);
        bool ok1 = g1.generateSeededLevel(42, 7, false);
        bool ok2 = g2.generateSeededLevel(42, 7, false);
        bool same = ok1 && ok2 && (g1.initialLevel.corePos == g2.initialLevel.corePos &&
                                   g1.initialLevel.exitPos == g2.initialLevel.exitPos);
        cout << "  Determinism (Seed 42): " << (same ? "IDENTICAL" : "DIFFERENT") << "\n";
        g1.generateSeededLevel(42, 7, true);
        return 0;
    }

    return -1;
}

// Main Application Entry Point

int main(int argc, char* argv[]) {
    string modeFlag = (argc > 1) ? string(argv[1]) : "";
    if (!modeFlag.empty()) {
        int cliResult = runTaskCli(modeFlag);
        if (cliResult >= 0) return cliResult;
    }

    const int screenW = 1180;
    const int screenH = 760;
    InitWindow(screenW, screenH, "Core Relay - CS-250 Lab 12");
    SetTargetFPS(60);

    CoreRelayGame game(true);
    if (modeFlag == "--task7") {
        game.inMenu = true;
    } else if (modeFlag == "--task8") {
        game.inMenu = false;
    } else if (modeFlag == "--task9") {
        game.inMenu = false;
        game.loadReferencePlan();
    }

    while (!WindowShouldClose()) {
        if (game.inMenu) {
            drawStartMenu(game, screenW, screenH);
            continue;
        }

        float timeNow = static_cast<float>(GetTime());
        float pulse = 0.5f + 0.5f * sin(timeNow * 4.5f);

        // Update Step (Playback Timer)
        if (game.status == SimStatus::Running) {
            game.stepTimer += GetFrameTime();
            while (game.stepTimer >= 0.5f && game.status == SimStatus::Running) {
                game.stepTimer -= 0.5f;
                game.stepTick(true);
            }
        }

        // Board & Panel Layout
        const int boardOriginX = 72;
        const int boardOriginY = 122;
        const int maxBoardPx = 510;
        const int panelX = 620;
        const int panelW = 535;

        Vector2 mousePos = GetMousePosition();
        Rectangle panelSeedBox = Rectangle{(float)panelX + 62, 212, 110, 28};
        handleSeedTextInput(game, panelSeedBox);
        Pos hoverTile = handleBoardClickInput(game, mousePos, boardOriginX, boardOriginY, maxBoardPx);

        // Drawing Step
        BeginDrawing();
        ClearBackground(Color{15, 23, 42, 255});

        drawHeaderBar(game, screenW);
        drawGameBoard(game, hoverTile, pulse, boardOriginX, boardOriginY, maxBoardPx);
        drawRightPanel(game, mousePos, panelX, panelW, panelSeedBox);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
