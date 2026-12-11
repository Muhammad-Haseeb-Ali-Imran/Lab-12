#include "core_relay.hpp"

#include <cmath>
#include <string>

using namespace std;

// Main Application Entry Point

int main(int argc, char* argv[]) {
    if (argc > 1 && string(argv[1]) == "--verify") {
        runConsoleVerification();
        return 0;
    }

    const int screenW = 1180;
    const int screenH = 760;
    InitWindow(screenW, screenH, "Core Relay - CS-250 Lab 12");
    SetTargetFPS(60);

    CoreRelayGame game(true);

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
