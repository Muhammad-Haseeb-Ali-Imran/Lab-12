#include "core_relay.hpp"

#include <random>
#include <string>

using namespace std;

// Task 7: UI Helpers & Start Menu Screen

string fitTextEnd(const string& text, int fontSize, int maxWidth) {
    if (MeasureText(text.c_str(), fontSize) <= maxWidth) return text;
    string trimmed = text;
    while (trimmed.size() > 3 && MeasureText((trimmed + "...").c_str(), fontSize) > maxWidth) {
        trimmed.pop_back();
    }
    return trimmed + "...";
}

string fitTextFront(const string& text, int fontSize, int maxWidth) {
    if (MeasureText(text.c_str(), fontSize) <= maxWidth) return text;
    string trimmed = text;
    while (trimmed.size() > 3 && MeasureText(("... " + trimmed).c_str(), fontSize) > maxWidth) {
        trimmed.erase(0, 1);
    }
    return "... " + trimmed;
}

bool drawStyledButton(Rectangle rect, const char* label, Color bg, bool enabled) {
    Vector2 mouse = GetMousePosition();
    bool hover = enabled && CheckCollisionPointRec(mouse, rect);
    Color baseCol = enabled ? bg : Color{51, 65, 85, 255};
    Color drawCol = hover ? ColorBrightness(baseCol, 0.18f) : baseCol;
    Color textCol = enabled ? WHITE : Color{148, 163, 184, 255};

    DrawRectangleRounded(Rectangle{rect.x + 2, rect.y + 3, rect.width, rect.height}, 0.25f, 8, Color{0, 0, 0, 95});
    DrawRectangleRounded(rect, 0.25f, 8, drawCol);
    DrawRectangleRoundedLines(rect, 0.25f, 8, hover ? WHITE : ColorBrightness(drawCol, 0.35f));

    int fontSize = 14;
    int tw = MeasureText(label, fontSize);
    DrawText(label,
             static_cast<int>(rect.x + (rect.width - tw) / 2),
             static_cast<int>(rect.y + (rect.height - fontSize) / 2),
             fontSize, textCol);

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void drawPanelCard(Rectangle rect, const char* headerTitle) {
    DrawRectangleRounded(Rectangle{rect.x + 3, rect.y + 4, rect.width, rect.height}, 0.04f, 8, Color{0, 0, 0, 110});
    DrawRectangleRounded(rect, 0.04f, 8, Color{30, 41, 59, 255});
    DrawRectangleRoundedLines(rect, 0.04f, 8, Color{51, 65, 85, 255});

    if (headerTitle && headerTitle[0] != '\0') {
        DrawText(headerTitle, static_cast<int>(rect.x + 14), static_cast<int>(rect.y + 10), 13, Color{148, 163, 184, 255});
        DrawLine(static_cast<int>(rect.x + 12), static_cast<int>(rect.y + 30),
                 static_cast<int>(rect.x + rect.width - 12), static_cast<int>(rect.y + 30), Color{51, 65, 85, 255});
    }
}

void handleSeedTextInput(CoreRelayGame& game, Rectangle seedBox) {
    Vector2 mouse = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        game.editingSeed = CheckCollisionPointRec(mouse, seedBox);
    }
    if (game.editingSeed) {
        int key = GetCharPressed();
        while (key > 0) {
            if (key >= '0' && key <= '9' && game.seedInputStr.size() < 9) {
                game.seedInputStr.push_back(static_cast<char>(key));
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !game.seedInputStr.empty()) {
            game.seedInputStr.pop_back();
        }
        if (IsKeyPressed(KEY_ENTER)) {
            game.editingSeed = false;
            game.parseSeedInput();
        }
    }
}

// Start Menu Screen
void drawStartMenu(CoreRelayGame& game, int screenW, int screenH) {
    int cardW = 640;
    int cardH = 545;
    int cardX = (screenW - cardW) / 2;
    int cardY = (screenH - cardH) / 2;
    int centerX = cardX + cardW / 2;

    Rectangle seedBox = Rectangle{(float)centerX - 115, (float)cardY + 302, 165, 36};
    handleSeedTextInput(game, seedBox);

    if (!game.editingSeed) {
        if (IsKeyPressed(KEY_RIGHT) && game.selectedGridSize < 13) game.selectedGridSize++;
        if (IsKeyPressed(KEY_LEFT) && game.selectedGridSize > 5) game.selectedGridSize--;
    }

    BeginDrawing();
    ClearBackground(Color{15, 23, 42, 255});

    drawPanelCard(Rectangle{(float)cardX, (float)cardY, (float)cardW, (float)cardH}, "");

    const char* title = "CORE RELAY";
    int titleW = MeasureText(title, 40);
    DrawText(title, cardX + (cardW - titleW) / 2, cardY + 28, 40, Color{248, 250, 252, 255});

    const char* sub = "CS-250 Lab 12 | Configure Maze Size & Generator Seed";
    int subW = MeasureText(sub, 16);
    DrawText(sub, cardX + (cardW - subW) / 2, cardY + 76, 16, Color{148, 163, 184, 255});

    DrawLine(cardX + 40, cardY + 108, cardX + cardW - 40, cardY + 108, Color{51, 65, 85, 255});

    const char* prompt = "Select Maze Dimensions (Default 7 x 7 per Task 5)";
    int promptW = MeasureText(prompt, 17);
    DrawText(prompt, cardX + (cardW - promptW) / 2, cardY + 126, 17, Color{125, 211, 252, 255});

    if (drawStyledButton(Rectangle{(float)centerX - 165, (float)cardY + 162, 60, 48}, "-",
                         Color{51, 65, 85, 255}, game.selectedGridSize > 5)) {
        game.selectedGridSize--;
    }

    Rectangle sizeBox = Rectangle{(float)centerX - 90, (float)cardY + 162, 180, 48};
    DrawRectangleRounded(sizeBox, 0.25f, 8, Color{22, 32, 51, 255});
    DrawRectangleRoundedLines(sizeBox, 0.25f, 8, Color{56, 189, 248, 255});
    string sizeStr = to_string(game.selectedGridSize) + " x " + to_string(game.selectedGridSize);
    int szW = MeasureText(sizeStr.c_str(), 24);
    DrawText(sizeStr.c_str(), centerX - szW / 2, cardY + 174, 24, WHITE);

    if (drawStyledButton(Rectangle{(float)centerX + 105, (float)cardY + 162, 60, 48}, "+",
                         Color{51, 65, 85, 255}, game.selectedGridSize < 13)) {
        game.selectedGridSize++;
    }

    int presets[4] = {5, 7, 9, 11};
    int startPresetX = centerX - 215;
    for (int i = 0; i < 4; ++i) {
        int nVal = presets[i];
        string pLbl = to_string(nVal) + "x" + to_string(nVal);
        Color btnCol = (game.selectedGridSize == nVal) ? Color{37, 99, 235, 255} : Color{30, 41, 59, 255};
        if (drawStyledButton(Rectangle{(float)startPresetX + i * 112, (float)cardY + 226, 96, 34}, pLbl.c_str(), btnCol, true)) {
            game.selectedGridSize = nVal;
        }
    }

    // Seed input box
    DrawText("Seed:", centerX - 170, cardY + 312, 16, Color{203, 213, 225, 255});
    DrawRectangleRounded(seedBox, 0.22f, 8, Color{15, 23, 42, 255});
    DrawRectangleRoundedLines(seedBox, 0.22f, 8, game.editingSeed ? Color{250, 204, 21, 255} : Color{71, 85, 105, 255});
    string dispSeed = game.seedInputStr + (game.editingSeed ? "_" : "");
    DrawText(dispSeed.c_str(), static_cast<int>(seedBox.x + 12), static_cast<int>(seedBox.y + 9), 18, WHITE);

    if (drawStyledButton(Rectangle{(float)centerX + 62, (float)cardY + 302, 115, 36}, "Randomize", Color{71, 85, 105, 255}, true)) {
        random_device rd;
        game.currentSeed = (rd() % 9000) + 1000;
        game.seedInputStr = to_string(game.currentSeed);
        game.editingSeed = false;
    }

    string startLabel = "Generate & Start " + to_string(game.selectedGridSize) + "x" + to_string(game.selectedGridSize) + " Map";
    if (drawStyledButton(Rectangle{(float)cardX + 70, (float)cardY + 362, (float)cardW - 140, 46},
                         startLabel.c_str(), Color{22, 163, 74, 255}, true)) {
        uint32_t s = game.parseSeedInput();
        if (game.generateSeededLevel(s, game.selectedGridSize, false)) {
            game.inMenu = false;
        }
    }

    if (drawStyledButton(Rectangle{(float)cardX + 70, (float)cardY + 422, (float)cardW - 140, 42},
                         "Play Fixed Training Map (5x5)", Color{13, 148, 136, 255}, true)) {
        game.loadFixedMap();
        game.inMenu = false;
    }

    if (game.genFailedLast) {
        int msgW = MeasureText(game.genStatusMsg.c_str(), 14);
        DrawText(game.genStatusMsg.c_str(), cardX + (cardW - msgW) / 2, cardY + 482, 14, Color{248, 113, 113, 255});
    } else {
        const char* hint = "Tip: Click Seed box to type any integer seed (e.g., 42)";
        int hW = MeasureText(hint, 13);
        DrawText(hint, cardX + (cardW - hW) / 2, cardY + 482, 13, Color{148, 163, 184, 255});
    }

    EndDrawing();
}
