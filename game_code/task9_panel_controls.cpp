#include "core_relay.hpp"

#include <algorithm>
#include <random>
#include <string>

using namespace std;

// Task 9: Right Panel Controls, Command Queues & Telemetry Diagnostics

namespace {
uint32_t rollFourDigitSeed() {
    random_device rd;
    return static_cast<uint32_t>((rd() % 9000) + 1000);
}

void drawMissionControlsCard(CoreRelayGame& game, int panelX, int panelW,
                             Rectangle panelSeedBox, bool isPlanning) {
    const float fx = static_cast<float>(panelX);
    const float fw = static_cast<float>(panelW);

    drawPanelCard(Rectangle{fx, 88.0f, fw, 162.0f}, "MISSION CONTROLS & SEEDED GENERATOR");

    // Row 1: Playback controls (Task 9)
    const bool canRun = (game.status == SimStatus::Planning || game.status == SimStatus::Paused);
    const bool canPause = (game.status == SimStatus::Running);
    const bool canStep = (game.status != SimStatus::Won && game.status != SimStatus::Failed);

    if (drawStyledButton(Rectangle{fx + 14.0f, 124.0f, 118.0f, 34.0f}, "Run",
                         Color{22, 163, 74, 255}, canRun)) {
        game.status = SimStatus::Running;
    }
    if (drawStyledButton(Rectangle{fx + 142.0f, 124.0f, 118.0f, 34.0f}, "Pause",
                         Color{217, 119, 6, 255}, canPause)) {
        game.status = SimStatus::Paused;
    }
    if (drawStyledButton(Rectangle{fx + 270.0f, 124.0f, 118.0f, 34.0f}, "Step",
                         Color{37, 99, 235, 255}, canStep)) {
        game.status = SimStatus::Paused;
        game.stepTick(true);
    }
    if (drawStyledButton(Rectangle{fx + 398.0f, 124.0f, 122.0f, 34.0f}, "Reset",
                         Color{71, 85, 105, 255}, true)) {
        game.resetSimulation(true);
    }

    // Row 2: Plan editing & map preset controls
    if (drawStyledButton(Rectangle{fx + 14.0f, 168.0f, 92.0f, 32.0f}, "+ Wait",
                         Color{51, 65, 85, 255}, isPlanning)) {
        game.appendWait(game.selectedRobot);
    }
    if (drawStyledButton(Rectangle{fx + 114.0f, 168.0f, 102.0f, 32.0f}, "Clear Plan",
                         Color{185, 28, 28, 255}, isPlanning)) {
        game.clearPlan(game.selectedRobot);
    }
    if (drawStyledButton(Rectangle{fx + 224.0f, 168.0f, 102.0f, 32.0f}, "Fixed Map",
                         Color{13, 148, 136, 255}, true)) {
        game.loadFixedMap();
    }
    if (drawStyledButton(Rectangle{fx + 334.0f, 168.0f, 90.0f, 32.0f}, "Broken Demo",
                         Color{120, 53, 15, 255}, true)) {
        game.loadBrokenDemoPlan();
    }
    if (drawStyledButton(Rectangle{fx + 432.0f, 168.0f, 88.0f, 32.0f}, "Ref Plan",
                         Color{30, 64, 175, 255}, true)) {
        game.loadReferencePlan();
    }

    // Row 3: Direct Seed Input & Generation Controls
    DrawText("Seed:", panelX + 16, 219, 14, Color{203, 213, 225, 255});
    DrawRectangleRounded(panelSeedBox, 0.22f, 6, Color{15, 23, 42, 255});
    const Color seedBorder = game.editingSeed ? Color{250, 204, 21, 255} : Color{71, 85, 105, 255};
    DrawRectangleRoundedLines(panelSeedBox, 0.22f, 6, seedBorder);

    const string seedDisplay = game.seedInputStr + (game.editingSeed ? "_" : "");
    DrawText(seedDisplay.c_str(), static_cast<int>(panelSeedBox.x + 8),
             static_cast<int>(panelSeedBox.y + 7), 14, WHITE);

    const string genLabel = "Gen " + to_string(game.selectedGridSize) + "x" + to_string(game.selectedGridSize);
    if (drawStyledButton(Rectangle{fx + 182.0f, 210.0f, 110.0f, 30.0f}, genLabel.c_str(),
                         Color{124, 58, 237, 255}, true)) {
        game.generateSeededLevel(game.parseSeedInput(), game.selectedGridSize, false);
    }
    if (drawStyledButton(Rectangle{fx + 300.0f, 210.0f, 106.0f, 30.0f}, "Rand Seed",
                         Color{71, 85, 105, 255}, true)) {
        game.generateSeededLevel(rollFourDigitSeed(), game.selectedGridSize, false);
    }
    if (drawStyledButton(Rectangle{fx + 414.0f, 210.0f, 106.0f, 30.0f}, "Force Fail",
                         Color{127, 29, 29, 255}, true)) {
        game.generateSeededLevel(game.parseSeedInput(), game.selectedGridSize, true);
    }
}

string formatRobotQueueSummary(const Robot& rob, SimStatus status, int panelW) {
    if (status == SimStatus::Planning) {
        string summary;
        for (size_t k = 0; k < rob.editablePlan.size(); ++k) {
            if (k > 0) {
                summary += " -> ";
            }
            const auto& cmd = rob.editablePlan[k];
            summary += (cmd.type == CmdType::Wait) ? "Wait" : posToCoord(cmd.target);
        }
        if (summary.empty()) {
            summary = "(no commands planned)";
        }
        return fitTextFront(summary, 13, panelW - 72);
    }

    string frontLabel = "Queue Front: ";
    if (rob.execQueue.empty()) {
        frontLabel += "(empty)";
    } else if (rob.execQueue.front().type == CmdType::Wait) {
        frontLabel += "Wait";
    } else {
        frontLabel += "Move " + posToCoord(rob.execQueue.front().target);
    }
    return frontLabel;
}

void drawCommandQueuesCard(CoreRelayGame& game, Vector2 mousePos, int panelX, int panelW) {
    const float fx = static_cast<float>(panelX);
    const float fw = static_cast<float>(panelW);

    drawPanelCard(Rectangle{fx, 260.0f, fw, 208.0f}, "ROBOT COMMAND QUEUES (CLICK ROW TO SELECT)");

    for (int i = 0; i < 3; ++i) {
        const int rowY = 298 + i * 54;
        const Rectangle rowRect{fx + 14.0f, static_cast<float>(rowY), fw - 28.0f, 46.0f};
        const bool selected = (i == game.selectedRobot);

        DrawRectangleRounded(rowRect, 0.2f, 6,
                             selected ? Color{38, 52, 77, 255} : Color{22, 32, 51, 255});
        DrawRectangleRoundedLines(rowRect, 0.2f, 6,
                                  selected ? game.current.robots[i].color : Color{51, 65, 85, 255});

        if (CheckCollisionPointRec(mousePos, rowRect) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            game.selectedRobot = i;
        }

        const Robot& rob = game.current.robots[i];
        DrawCircle(panelX + 30, rowY + 23, 11.0f, rob.color);
        const string sym(1, rob.symbol);
        DrawText(sym.c_str(), panelX + 26, rowY + 16, 15, Color{15, 23, 42, 255});

        const string heading = rob.name + "  [" + posToCoord(rob.pos) + "]";
        DrawText(heading.c_str(), panelX + 50, rowY + 6, 15, rob.color);

        const string detail = formatRobotQueueSummary(rob, game.status, panelW);
        DrawText(detail.c_str(), panelX + 50, rowY + 25, 13, Color{226, 232, 240, 255});
    }
}

void drawDiagnosticsCard(CoreRelayGame& game, int panelX, int panelW) {
    const float fx = static_cast<float>(panelX);
    const float fw = static_cast<float>(panelW);

    drawPanelCard(Rectangle{fx, 480.0f, fw, 257.0f}, "TELEMETRY & BLOCKED MOVE DIAGNOSTICS");

    int logTopY = 516;
    if (!game.outcomeReason.empty()) {
        const bool won = (game.status == SimStatus::Won);
        const Color bannerBg = won ? Color{20, 83, 45, 255} : Color{127, 29, 29, 255};
        const Color bannerFg = won ? Color{134, 239, 172, 255} : Color{252, 165, 165, 255};

        DrawRectangleRounded(Rectangle{fx + 14.0f, 514.0f, fw - 28.0f, 26.0f}, 0.25f, 6, bannerBg);
        DrawText(game.outcomeReason.c_str(), panelX + 24, 520, 14, bannerFg);
        logTopY = 546;
    }

    const int visibleCap = game.outcomeReason.empty() ? 10 : 9;
    const int totalLogs = static_cast<int>(game.logs.size());
    const int firstIdx = max(0, totalLogs - visibleCap);

    for (int idx = firstIdx; idx < totalLogs; ++idx) {
        const int lineY = logTopY + (idx - firstIdx) * 20;
        const auto& item = game.logs[idx];
        const string rawLine = "Tick " + to_string(item.tick) + " | " + item.message;
        const string clipped = fitTextEnd(rawLine, 12, panelW - 32);
        const Color lineInk = item.isBlocked ? Color{248, 113, 113, 255} : Color{203, 213, 225, 255};
        DrawText(clipped.c_str(), panelX + 16, lineY, 12, lineInk);
    }
}
} // namespace

void drawRightPanel(CoreRelayGame& game, Vector2 mousePos,
                    int panelX, int panelW, Rectangle panelSeedBox) {
    const bool isPlanning = (game.status == SimStatus::Planning);
    drawMissionControlsCard(game, panelX, panelW, panelSeedBox, isPlanning);
    drawCommandQueuesCard(game, mousePos, panelX, panelW);
    drawDiagnosticsCard(game, panelX, panelW);
}