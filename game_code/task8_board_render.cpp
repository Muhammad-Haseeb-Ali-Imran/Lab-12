#include "core_relay.hpp"

#include <algorithm>
#include <array>
#include <string>

using namespace std;

// Task 8: Board Click Planning, Header Bar, Terrain, Route Overlays & Entities

namespace {
struct StatusBadgeStyle {
    const char* label;
    Color bg;
    Color fg;
};

StatusBadgeStyle statusBadgeFor(SimStatus status) {
    switch (status) {
        case SimStatus::Running:
            return {"SIMULATION RUNNING", Color{6, 78, 59, 255}, Color{110, 231, 183, 255}};
        case SimStatus::Paused:
            return {"PAUSED", Color{120, 53, 15, 255}, Color{253, 186, 116, 255}};
        case SimStatus::Won:
            return {"MISSION WON!", Color{20, 83, 45, 255}, Color{134, 239, 172, 255}};
        case SimStatus::Failed:
            return {"MISSION FAILED", Color{127, 29, 29, 255}, Color{252, 165, 165, 255}};
        case SimStatus::Planning:
        default:
            return {"PLANNING MODE", Color{30, 58, 138, 255}, Color{147, 197, 253, 255}};
    }
}

void drawTileFeatures(Terrain t, const LevelState& lvl, int x, int y, int tileSize, int tagFont) {
    switch (t) {
        case Terrain::Plate: {
            DrawRectangle(x + 4, y + 4, tileSize - 8, tileSize - 8, Color{186, 230, 253, 255});
            DrawRectangleLinesEx(Rectangle{static_cast<float>(x + 4), static_cast<float>(y + 4),
                                           static_cast<float>(tileSize - 8), static_cast<float>(tileSize - 8)},
                                 2.0f, Color{2, 132, 199, 255});
            DrawText("PLATE", x + 5, y + 5, tagFont, Color{3, 105, 161, 255});
            break;
        }
        case Terrain::Gate: {
            if (lvl.gateOpen) {
                DrawRectangle(x + 3, y + 3, tileSize - 6, tileSize - 6, Color{187, 247, 208, 255});
                DrawRectangleLinesEx(Rectangle{static_cast<float>(x + 3), static_cast<float>(y + 3),
                                               static_cast<float>(tileSize - 6), static_cast<float>(tileSize - 6)},
                                     2.0f, Color{22, 163, 74, 255});
                DrawText("OPEN", x + 5, y + 5, tagFont, Color{21, 128, 61, 255});
            } else {
                DrawRectangle(x + 3, y + 3, tileSize - 6, tileSize - 6, Color{254, 202, 202, 255});
                const int barGap = max(8, tileSize / 6);
                for (int offset = barGap; offset < tileSize - 6; offset += barGap) {
                    DrawLineEx(Vector2{static_cast<float>(x + offset), static_cast<float>(y + 4)},
                               Vector2{static_cast<float>(x + offset), static_cast<float>(y + tileSize - 4)},
                               2.5f, Color{220, 38, 38, 190});
                }
                DrawText("GATE", x + 5, y + 5, tagFont, Color{153, 27, 27, 255});
            }
            break;
        }
        case Terrain::Switch: {
            DrawRectangle(x + 4, y + 4, tileSize - 8, tileSize - 8, Color{254, 240, 138, 255});
            DrawRectangleLinesEx(Rectangle{static_cast<float>(x + 4), static_cast<float>(y + 4),
                                           static_cast<float>(tileSize - 8), static_cast<float>(tileSize - 8)},
                                 2.0f, Color{217, 119, 6, 255});
            DrawText("SWITCH", x + 5, y + 5, tagFont, Color{146, 64, 14, 255});
            break;
        }
        case Terrain::Exit: {
            DrawRectangle(x + 3, y + 3, tileSize - 6, tileSize - 6, Color{167, 243, 208, 255});
            DrawRectangleLinesEx(Rectangle{static_cast<float>(x + 3), static_cast<float>(y + 3),
                                           static_cast<float>(tileSize - 6), static_cast<float>(tileSize - 6)},
                                 2.5f, Color{5, 150, 105, 255});
            DrawText("EXIT", x + 5, y + 5, tagFont, Color{6, 95, 70, 255});
            break;
        }
        default:
            break;
    }
}
} // namespace

Pos handleBoardClickInput(CoreRelayGame& game, Vector2 mousePos,
                          int boardOriginX, int boardOriginY, int maxBoardPx) {
    const int tileSize = maxBoardPx / max(game.current.rows, game.current.cols);
    const int boardW = game.current.cols * tileSize;
    const int boardH = game.current.rows * tileSize;

    Pos hoverTile(-1, -1);
    const bool insideX = mousePos.x >= boardOriginX && mousePos.x < boardOriginX + boardW;
    const bool insideY = mousePos.y >= boardOriginY && mousePos.y < boardOriginY + boardH;
    if (insideX && insideY) {
        hoverTile.c = static_cast<int>((mousePos.x - boardOriginX) / tileSize);
        hoverTile.r = static_cast<int>((mousePos.y - boardOriginY) / tileSize);
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverTile.r >= 0) {
        for (int i = 0; i < 3; ++i) {
            if (game.current.robots[i].pos == hoverTile) {
                game.selectedRobot = i;
                return hoverTile;
            }
        }
        if (game.status == SimStatus::Planning) {
            game.appendWaypoint(game.selectedRobot, hoverTile);
        }
    }

    return hoverTile;
}

void drawHeaderBar(CoreRelayGame& game, int screenW) {
    // Top Navigation & Status Header Bar
    DrawRectangle(0, 0, screenW, 74, Color{22, 32, 51, 255});
    DrawLine(0, 74, screenW, 74, Color{51, 65, 85, 255});

    DrawCircle(32, 30, 8, Color{56, 189, 248, 255});
    DrawCircle(32, 30, 4, WHITE);
    DrawText("CORE RELAY", 50, 16, 28, Color{248, 250, 252, 255});
    DrawText(game.genStatusMsg.c_str(), 50, 48, 13,
             game.genFailedLast ? Color{248, 113, 113, 255} : Color{148, 163, 184, 255});

    // Tick Counter Pill
    const bool nearLimit = game.tick >= game.maxTicks - 2;
    const Rectangle tickPill{430.0f, 18.0f, 165.0f, 38.0f};
    DrawRectangleRounded(tickPill, 0.3f, 8, Color{30, 41, 59, 255});
    DrawRectangleRoundedLines(tickPill, 0.3f, 8,
                              nearLimit ? Color{248, 113, 113, 255} : Color{56, 189, 248, 255});
    const string tickHeader = "TICK  " + to_string(game.tick) + " / " + to_string(game.maxTicks);
    DrawText(tickHeader.c_str(), 448, 28, 19,
             nearLimit ? Color{252, 165, 165, 255} : Color{125, 211, 252, 255});

    // Mission Status Badge
    const StatusBadgeStyle badge = statusBadgeFor(game.status);
    const Rectangle statusPill{610.0f, 18.0f, 220.0f, 38.0f};
    DrawRectangleRounded(statusPill, 0.3f, 8, badge.bg);
    DrawRectangleRoundedLines(statusPill, 0.3f, 8, badge.fg);
    const int stW = MeasureText(badge.label, 17);
    DrawText(badge.label, static_cast<int>(statusPill.x + (statusPill.width - stW) / 2), 29, 17, badge.fg);

    if (drawStyledButton(Rectangle{1055.0f, 18.0f, 100.0f, 38.0f}, "Menu (NxN)", Color{51, 65, 85, 255}, true)) {
        game.inMenu = true;
    }

    DrawText("Click robot, then click tiles", 848, 22, 13, Color{148, 163, 184, 255});
    DrawText("Click Seed box to enter seed", 848, 42, 13, Color{148, 163, 184, 255});
}

void drawGameBoard(CoreRelayGame& game, Pos hoverTile, float pulse,
                   int boardOriginX, int boardOriginY, int maxBoardPx) {
    const int tileSize = maxBoardPx / max(game.current.rows, game.current.cols);
    const int boardW = game.current.cols * tileSize;
    const int boardH = game.current.rows * tileSize;

    // Board Frame Backing
    const Rectangle frameRect{static_cast<float>(boardOriginX - 36), static_cast<float>(boardOriginY - 34),
                              static_cast<float>(boardW + 52), static_cast<float>(boardH + 50)};
    DrawRectangleRounded(frameRect, 0.03f, 8, Color{22, 32, 51, 255});
    DrawRectangleRoundedLines(frameRect, 0.03f, 8, Color{51, 65, 85, 255});

    // Column & Row Coordinate Labels
    const int coordFont = (tileSize < 45) ? 13 : 18;
    for (int c = 0; c < game.current.cols; ++c) {
        const string colLbl(1, static_cast<char>('A' + c));
        const int cw = MeasureText(colLbl.c_str(), coordFont);
        DrawText(colLbl.c_str(), boardOriginX + c * tileSize + (tileSize - cw) / 2,
                 boardOriginY - 24, coordFont, Color{148, 163, 184, 255});
    }
    for (int r = 0; r < game.current.rows; ++r) {
        const string rowLbl = to_string(r + 1);
        const int rw = MeasureText(rowLbl.c_str(), coordFont);
        DrawText(rowLbl.c_str(), boardOriginX - 22 - rw / 2,
                 boardOriginY + r * tileSize + tileSize / 2 - coordFont / 2, coordFont, Color{148, 163, 184, 255});
    }

    // Draw Grid Tiles
    const int tileTagFont = (tileSize < 50) ? 9 : 12;
    for (int r = 0; r < game.current.rows; ++r) {
        for (int c = 0; c < game.current.cols; ++c) {
            const int x = boardOriginX + c * tileSize;
            const int y = boardOriginY + r * tileSize;
            const Terrain t = game.current.grid[r][c];

            if (t == Terrain::Wall) {
                DrawRectangle(x, y, tileSize, tileSize, Color{30, 41, 59, 255});
                DrawRectangle(x + 2, y + 2, tileSize - 4, tileSize - 4, Color{51, 65, 85, 255});
                DrawLine(x + 2, y + 2, x + tileSize - 3, y + 2, Color{71, 85, 105, 255});
                DrawLine(x + 2, y + 2, x + 2, y + tileSize - 3, Color{71, 85, 105, 255});
                DrawLine(x + 2, y + tileSize - 3, x + tileSize - 3, y + tileSize - 3, Color{15, 23, 42, 255});
            } else {
                const Color floorBase = ((r + c) % 2 == 0) ? Color{203, 213, 225, 255} : Color{216, 224, 234, 255};
                DrawRectangle(x, y, tileSize, tileSize, floorBase);
                DrawRectangleLines(x, y, tileSize, tileSize, Color{148, 163, 184, 180});

                drawTileFeatures(t, game.current, x, y, tileSize, tileTagFont);

                if (game.status == SimStatus::Planning && hoverTile == Pos(r, c)) {
                    const Color selCol = game.current.robots[game.selectedRobot].color;
                    DrawRectangle(x + 2, y + 2, tileSize - 4, tileSize - 4, Fade(selCol, 0.22f));
                    DrawRectangleLinesEx(Rectangle{static_cast<float>(x + 2), static_cast<float>(y + 2),
                                                   static_cast<float>(tileSize - 4), static_cast<float>(tileSize - 4)},
                                         2.5f, selCol);
                }
            }

            if (game.lastBlockedTile == Pos(r, c)) {
                DrawRectangle(x + 2, y + 2, tileSize - 4, tileSize - 4, Fade(RED, 0.25f + 0.15f * pulse));
                DrawRectangleLinesEx(Rectangle{static_cast<float>(x + 2), static_cast<float>(y + 2),
                                               static_cast<float>(tileSize - 4), static_cast<float>(tileSize - 4)},
                                     3.5f, Color{239, 68, 68, 255});
            }
        }
    }

    // Draw Planned Routes Overlay with Step Numbers (Task 8)
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < 3; ++i) {
            const bool isSel = (i == game.selectedRobot);
            if ((pass == 0 && isSel) || (pass == 1 && !isSel)) {
                continue;
            }

            Pos prev = game.initialLevel.robots[i].startPos;
            const Color baseCol = game.current.robots[i].color;
            const Color routeCol = Fade(baseCol, isSel ? 0.95f : 0.40f);
            int stepNum = 0;

            for (const auto& cmd : game.initialLevel.robots[i].editablePlan) {
                if (cmd.type != CmdType::Move) {
                    continue;
                }
                ++stepNum;
                const int x1 = boardOriginX + prev.c * tileSize + tileSize / 2;
                const int y1 = boardOriginY + prev.r * tileSize + tileSize / 2;
                const int x2 = boardOriginX + cmd.target.c * tileSize + tileSize / 2;
                const int y2 = boardOriginY + cmd.target.r * tileSize + tileSize / 2;

                if (isSel) {
                    DrawLineEx(Vector2{static_cast<float>(x1), static_cast<float>(y1)},
                               Vector2{static_cast<float>(x2), static_cast<float>(y2)},
                               6.0f, Color{15, 23, 42, 140});
                }
                DrawLineEx(Vector2{static_cast<float>(x1), static_cast<float>(y1)},
                           Vector2{static_cast<float>(x2), static_cast<float>(y2)},
                           isSel ? 3.5f : 2.0f, routeCol);

                const float nodeR = isSel ? max(6.0f, tileSize * 0.11f) : 4.0f;
                DrawCircle(x2, y2, nodeR, Color{15, 23, 42, 220});
                DrawCircle(x2, y2, nodeR - 1.5f, routeCol);

                if (isSel && tileSize >= 42) {
                    const string sLbl = to_string(stepNum);
                    const int sw = MeasureText(sLbl.c_str(), 10);
                    DrawText(sLbl.c_str(), x2 - sw / 2, y2 - 5, 10, Color{15, 23, 42, 255});
                }
                prev = cmd.target;
            }
        }
    }

    // Draw Power Core Energy Orb
    if (!game.current.coreCollected && game.current.corePos.r >= 0) {
        const int cx = boardOriginX + game.current.corePos.c * tileSize + tileSize / 2;
        const int cy = boardOriginY + game.current.corePos.r * tileSize + tileSize / 2;
        const float baseR = tileSize * 0.22f;

        DrawCircle(cx, cy, baseR + 4.0f * pulse, Fade(Color{192, 132, 252, 255}, 0.30f));
        DrawCircle(cx, cy, baseR, Color{147, 51, 234, 255});
        DrawCircle(cx, cy, baseR * 0.55f, Color{233, 213, 255, 255});
        if (tileSize >= 45) {
            const int cw = MeasureText("CORE", 10);
            DrawText("CORE", cx - cw / 2, static_cast<int>(cy + baseR + 2), 10, Color{88, 28, 135, 255});
        }
    }

    // Draw Cargo Cart (distinguishing MOVING vs FROZEN)
    if (game.current.cartPos.r >= 0) {
        const int pad = max(4, tileSize / 10);
        const int ch = max(14, tileSize / 4);
        const int cx = boardOriginX + game.current.cartPos.c * tileSize + pad;
        const int cy = boardOriginY + game.current.cartPos.r * tileSize + tileSize - ch - 6;
        const int cw = tileSize - pad * 2;

        const Color cartBody = game.current.cartFrozen ? Color{14, 165, 233, 255} : Color{180, 83, 9, 255};
        const Color cartTrim = game.current.cartFrozen ? Color{186, 230, 253, 255} : Color{253, 224, 71, 255};

        DrawRectangleRounded(Rectangle{static_cast<float>(cx + 2), static_cast<float>(cy + 2),
                                       static_cast<float>(cw), static_cast<float>(ch)}, 0.25f, 6, Color{0, 0, 0, 100});
        DrawRectangleRounded(Rectangle{static_cast<float>(cx), static_cast<float>(cy),
                                       static_cast<float>(cw), static_cast<float>(ch)}, 0.25f, 6, cartBody);
        DrawRectangleRoundedLines(Rectangle{static_cast<float>(cx), static_cast<float>(cy),
                                            static_cast<float>(cw), static_cast<float>(ch)}, 0.25f, 6, cartTrim);

        DrawCircle(cx + 6, cy + ch + 2, 3.0f, Color{30, 41, 59, 255});
        DrawCircle(cx + cw - 6, cy + ch + 2, 3.0f, Color{30, 41, 59, 255});

        if (tileSize >= 45) {
            const char* cLbl = game.current.cartFrozen ? "FROZEN" : "MOVING";
            const int lw = MeasureText(cLbl, 10);
            DrawText(cLbl, cx + (cw - lw) / 2, cy + (ch - 10) / 2, 10, WHITE);
        }
    }

    // Draw Robots
    const int symFont = (tileSize < 45) ? 14 : 20;
    for (int i = 0; i < 3; ++i) {
        const Robot& rob = game.current.robots[i];
        const int cx = boardOriginX + rob.pos.c * tileSize + tileSize / 2;
        const int cy = boardOriginY + rob.pos.r * tileSize + tileSize / 2;
        const float radius = tileSize * 0.29f;

        if (i == game.selectedRobot) {
            DrawCircle(cx, cy, radius + 5.0f + 2.0f * pulse, Fade(Color{250, 204, 21, 255}, 0.45f));
            DrawCircleLines(cx, cy, radius + 4.0f, Color{250, 204, 21, 255});
        }

        DrawCircle(cx + 2, cy + 3, radius, Color{15, 23, 42, 130});
        DrawCircle(cx, cy, radius, Color{15, 23, 42, 255});
        DrawCircle(cx, cy, radius - 2.0f, rob.color);
        DrawCircle(static_cast<int>(cx - radius * 0.25f), static_cast<int>(cy - radius * 0.25f),
                   radius * 0.25f, Fade(WHITE, 0.35f));

        const string sym(1, rob.symbol);
        const int sw = MeasureText(sym.c_str(), symFont);
        DrawText(sym.c_str(), cx - sw / 2, cy - symFont / 2, symFont, Color{15, 23, 42, 255});

        // Core carried indicator on Runner
        if (rob.id == RobotId::Runner && game.current.coreCollected) {
            const int orbX = static_cast<int>(cx + radius * 0.72f);
            const int orbY = static_cast<int>(cy - radius * 0.72f);
            DrawCircle(orbX, orbY, max(6.0f, radius * 0.38f), Color{15, 23, 42, 255});
            DrawCircle(orbX, orbY, max(4.5f, radius * 0.30f), Color{168, 85, 247, 255});
        }
    }
}