#include "core_relay.hpp"

#include <algorithm>
#include <random>
#include <string>

using namespace std;

// Task 9: Right Panel Controls, Command Queues & Telemetry Diagnostics

void drawRightPanel(CoreRelayGame& game, Vector2 mousePos,
                    int panelX, int panelW, Rectangle panelSeedBox) {
    bool isPlanning = (game.status == SimStatus::Planning);

    drawPanelCard(Rectangle{(float)panelX, 88, (float)panelW, 162}, "MISSION CONTROLS & SEEDED GENERATOR");

    // Row 1: Playback controls (Task 9)
    if (drawStyledButton(Rectangle{(float)panelX + 14, 124, 118, 34}, "Run", Color{22, 163, 74, 255},
                         game.status == SimStatus::Planning || game.status == SimStatus::Paused)) {
        game.status = SimStatus::Running;
    }
    if (drawStyledButton(Rectangle{(float)panelX + 142, 124, 118, 34}, "Pause", Color{217, 119, 6, 255},
                         game.status == SimStatus::Running)) {
        game.status = SimStatus::Paused;
    }
    if (drawStyledButton(Rectangle{(float)panelX + 270, 124, 118, 34}, "Step", Color{37, 99, 235, 255},
                         game.status != SimStatus::Won && game.status != SimStatus::Failed)) {
        game.status = SimStatus::Paused;
        game.stepTick(true);
    }
    if (drawStyledButton(Rectangle{(float)panelX + 398, 124, 122, 34}, "Reset", Color{71, 85, 105, 255}, true)) {
        game.resetSimulation(true);
    }

    // Row 2: Plan editing & map preset controls
    if (drawStyledButton(Rectangle{(float)panelX + 14, 168, 92, 32}, "+ Wait", Color{51, 65, 85, 255}, isPlanning)) {
        game.appendWait(game.selectedRobot);
    }
    if (drawStyledButton(Rectangle{(float)panelX + 114, 168, 102, 32}, "Clear Plan", Color{185, 28, 28, 255}, isPlanning)) {
        game.clearPlan(game.selectedRobot);
    }
    if (drawStyledButton(Rectangle{(float)panelX + 224, 168, 102, 32}, "Fixed Map", Color{13, 148, 136, 255}, true)) {
        game.loadFixedMap();
    }
    if (drawStyledButton(Rectangle{(float)panelX + 334, 168, 90, 32}, "Broken Demo", Color{120, 53, 15, 255}, true)) {
        game.loadBrokenDemoPlan();
    }
    if (drawStyledButton(Rectangle{(float)panelX + 432, 168, 88, 32}, "Ref Plan", Color{30, 64, 175, 255}, true)) {
        game.loadReferencePlan();
    }

    // Row 3: Direct Seed Input & Generation Controls
    DrawText("Seed:", panelX + 16, 219, 14, Color{203, 213, 225, 255});
    DrawRectangleRounded(panelSeedBox, 0.22f, 6, Color{15, 23, 42, 255});
    DrawRectangleRoundedLines(panelSeedBox, 0.22f, 6, game.editingSeed ? Color{250, 204, 21, 255} : Color{71, 85, 105, 255});
    string dispSeed = game.seedInputStr + (game.editingSeed ? "_" : "");
    DrawText(dispSeed.c_str(), static_cast<int>(panelSeedBox.x + 8), static_cast<int>(panelSeedBox.y + 7), 14, WHITE);

    string genSeedLbl = "Gen " + to_string(game.selectedGridSize) + "x" + to_string(game.selectedGridSize);
    if (drawStyledButton(Rectangle{(float)panelX + 182, 210, 110, 30}, genSeedLbl.c_str(), Color{124, 58, 237, 255}, true)) {
        uint32_t s = game.parseSeedInput();
        game.generateSeededLevel(s, game.selectedGridSize, false);
    }
    if (drawStyledButton(Rectangle{(float)panelX + 300, 210, 106, 30}, "Rand Seed", Color{71, 85, 105, 255}, true)) {
        random_device rd;
        uint32_t nextSeed = (rd() % 9000) + 1000;
        game.generateSeededLevel(nextSeed, game.selectedGridSize, false);
    }
    if (drawStyledButton(Rectangle{(float)panelX + 414, 210, 106, 30}, "Force Fail", Color{127, 29, 29, 255}, true)) {
        uint32_t s = game.parseSeedInput();
        game.generateSeededLevel(s, game.selectedGridSize, true);
    }

    // Command Rows Card
    drawPanelCard(Rectangle{(float)panelX, 260, (float)panelW, 208}, "ROBOT COMMAND QUEUES (CLICK ROW TO SELECT)");

    for (int i = 0; i < 3; ++i) {
        int rowY = 298 + i * 54;
        Rectangle rowRect = Rectangle{(float)panelX + 14, (float)rowY, (float)panelW - 28, 46};
        bool isSel = (i == game.selectedRobot);

        DrawRectangleRounded(rowRect, 0.2f, 6, isSel ? Color{38, 52, 77, 255} : Color{22, 32, 51, 255});
        DrawRectangleRoundedLines(rowRect, 0.2f, 6, isSel ? game.current.robots[i].color : Color{51, 65, 85, 255});

        if (CheckCollisionPointRec(mousePos, rowRect) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            game.selectedRobot = i;
        }

        const Robot& rob = game.current.robots[i];
        DrawCircle(panelX + 30, rowY + 23, 11.0f, rob.color);
        string sym(1, rob.symbol);
        DrawText(sym.c_str(), panelX + 26, rowY + 16, 15, Color{15, 23, 42, 255});

        string title = rob.name + "  [" + posToCoord(rob.pos) + "]";
        DrawText(title.c_str(), panelX + 50, rowY + 6, 15, rob.color);

        string cmdStr;
        if (game.status == SimStatus::Planning) {
            for (size_t k = 0; k < rob.editablePlan.size(); ++k) {
                if (k > 0) cmdStr += " -> ";
                cmdStr += (rob.editablePlan[k].type == CmdType::Wait)
                              ? "Wait"
                              : posToCoord(rob.editablePlan[k].target);
            }
            if (cmdStr.empty()) cmdStr = "(no commands planned)";
            cmdStr = fitTextFront(cmdStr, 13, panelW - 72);
        } else {
            cmdStr = "Queue Front: ";
            if (rob.execQueue.empty()) cmdStr += "(empty)";
            else if (rob.execQueue.front().type == CmdType::Wait) cmdStr += "Wait";
            else cmdStr += "Move " + posToCoord(rob.execQueue.front().target);
        }
        DrawText(cmdStr.c_str(), panelX + 50, rowY + 25, 13, Color{226, 232, 240, 255});
    }

    // Event Log & Blocked Move Diagnostics Card (Task 9)
    drawPanelCard(Rectangle{(float)panelX, 480, (float)panelW, 257}, "TELEMETRY & BLOCKED MOVE DIAGNOSTICS");

    int logStartY = 516;
    if (!game.outcomeReason.empty()) {
        Color bannerBg = (game.status == SimStatus::Won) ? Color{20, 83, 45, 255} : Color{127, 29, 29, 255};
        Color bannerFg = (game.status == SimStatus::Won) ? Color{134, 239, 172, 255} : Color{252, 165, 165, 255};
        DrawRectangleRounded(Rectangle{(float)panelX + 14, 514, (float)panelW - 28, 26}, 0.25f, 6, bannerBg);
        DrawText(game.outcomeReason.c_str(), panelX + 24, 520, 14, bannerFg);
        logStartY = 546;
    }

    int maxLines = game.outcomeReason.empty() ? 10 : 9;
    int startIdx = max(0, static_cast<int>(game.logs.size()) - maxLines);
    for (int idx = startIdx; idx < static_cast<int>(game.logs.size()); ++idx) {
        int lineY = logStartY + (idx - startIdx) * 20;
        const auto& entry = game.logs[idx];
        string line = "Tick " + to_string(entry.tick) + " | " + entry.message;
        line = fitTextEnd(line, 12, panelW - 32);
        Color lineCol = entry.isBlocked ? Color{248, 113, 113, 255} : Color{203, 213, 225, 255};
        DrawText(line.c_str(), panelX + 16, lineY, 12, lineCol);
    }
}
