#include "core_relay.hpp"

#include <array>
#include <random>
#include <string>

using namespace std;

// Task 7: UI Helpers & Start Menu Screen

string fitTextEnd(const string& text, int fontSize, int maxWidth) {
    if (MeasureText(text.c_str(), fontSize) <= maxWidth) {
        return text;
    }
    string out = text;
    while (out.size() > 3 && MeasureText((out + "...").c_str(), fontSize) > maxWidth) {
        out.pop_back();
    }
    return out + "...";
}

string fitTextFront(const string& text, int fontSize, int maxWidth) {
    if (MeasureText(text.c_str(), fontSize) <= maxWidth) {
        return text;
    }
    string out = text;
    while (out.size() > 3 && MeasureText(("... " + out).c_str(), fontSize) > maxWidth) {
        out.erase(0, 1);
    }
    return "... " + out;
}

bool drawStyledButton(Rectangle rect, const char* label, Color bg, bool enabled) {
    const Vector2 cursor = GetMousePosition();
    const bool hovered = enabled && CheckCollisionPointRec(cursor, rect);
    const Color fillBase = enabled ? bg : Color{51, 65, 85, 255};
    const Color fillNow = hovered ? ColorBrightness(fillBase, 0.18f) : fillBase;
    const Color inkColor = enabled ? WHITE : Color{148, 163, 184, 255};

    const Rectangle shadowRect{rect.x + 2, rect.y + 3, rect.width, rect.height};
    DrawRectangleRounded(shadowRect, 0.25f, 8, Color{0, 0, 0, 95});
    DrawRectangleRounded(rect, 0.25f, 8, fillNow);
    DrawRectangleRoundedLines(rect, 0.25f, 8, hovered ? WHITE : ColorBrightness(fillNow, 0.35f));

    constexpr int textSize = 14;
    const int labelWidth = MeasureText(label, textSize);
    const int textX = static_cast<int>(rect.x + (rect.width - labelWidth) / 2);
    const int textY = static_cast<int>(rect.y + (rect.height - textSize) / 2);
    DrawText(label, textX, textY, textSize, inkColor);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void drawPanelCard(Rectangle rect, const char* headerTitle) {
    const Rectangle dropShadow{rect.x + 3, rect.y + 4, rect.width, rect.height};
    DrawRectangleRounded(dropShadow, 0.04f, 8, Color{0, 0, 0, 110});
    DrawRectangleRounded(rect, 0.04f, 8, Color{30, 41, 59, 255});
    DrawRectangleRoundedLines(rect, 0.04f, 8, Color{51, 65, 85, 255});

    if (headerTitle != nullptr && headerTitle[0] != '\0') {
        DrawText(headerTitle, static_cast<int>(rect.x + 14), static_cast<int>(rect.y + 10), 13, Color{148, 163, 184, 255});
        DrawLine(static_cast<int>(rect.x + 12), static_cast<int>(rect.y + 30),
                 static_cast<int>(rect.x + rect.width - 12), static_cast<int>(rect.y + 30), Color{51, 65, 85, 255});
    }
}

void handleSeedTextInput(CoreRelayGame& game, Rectangle seedBox) {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        game.editingSeed = CheckCollisionPointRec(GetMousePosition(), seedBox);
    }
    if (!game.editingSeed) {
        return;
    }

    for (int ch = GetCharPressed(); ch > 0; ch = GetCharPressed()) {
        if (ch >= '0' && ch <= '9' && game.seedInputStr.size() < 9) {
            game.seedInputStr.push_back(static_cast<char>(ch));
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE) && !game.seedInputStr.empty()) {
        game.seedInputStr.pop_back();
    }

    if (IsKeyPressed(KEY_ENTER)) {
        game.editingSeed = false;
        game.parseSeedInput();
    }
}

// Start Menu Screen
void drawStartMenu(CoreRelayGame& game, int screenW, int screenH) {
    constexpr int cardW = 640;
    constexpr int cardH = 545;
    const int cardX = (screenW - cardW) / 2;
    const int cardY = (screenH - cardH) / 2;
    const int centerX = cardX + cardW / 2;

    const Rectangle seedBox{static_cast<float>(centerX - 115), static_cast<float>(cardY + 302), 165.0f, 36.0f};
    handleSeedTextInput(game, seedBox);

    if (!game.editingSeed) {
        if (IsKeyPressed(KEY_RIGHT) && game.selectedGridSize < 13) {
            ++game.selectedGridSize;
        }
        if (IsKeyPressed(KEY_LEFT) && game.selectedGridSize > 5) {
            --game.selectedGridSize;
        }
    }

    BeginDrawing();
    ClearBackground(Color{15, 23, 42, 255});

    drawPanelCard(Rectangle{static_cast<float>(cardX), static_cast<float>(cardY),
                            static_cast<float>(cardW), static_cast<float>(cardH)}, "");

    const char* title = "CORE RELAY";
    const int titleW = MeasureText(title, 40);
    DrawText(title, cardX + (cardW - titleW) / 2, cardY + 28, 40, Color{248, 250, 252, 255});

    const char* sub = "CS-250 Lab 12 | Configure Maze Size & Generator Seed";
    const int subW = MeasureText(sub, 16);
    DrawText(sub, cardX + (cardW - subW) / 2, cardY + 76, 16, Color{148, 163, 184, 255});

    DrawLine(cardX + 40, cardY + 108, cardX + cardW - 40, cardY + 108, Color{51, 65, 85, 255});

    const char* prompt = "Select Maze Dimensions (Default 7 x 7 per Task 5)";
    const int promptW = MeasureText(prompt, 17);
    DrawText(prompt, cardX + (cardW - promptW) / 2, cardY + 126, 17, Color{125, 211, 252, 255});

    if (drawStyledButton(Rectangle{static_cast<float>(centerX - 165), static_cast<float>(cardY + 162), 60.0f, 48.0f},
                         "-", Color{51, 65, 85, 255}, game.selectedGridSize > 5)) {
        --game.selectedGridSize;
    }

    const Rectangle sizeBox{static_cast<float>(centerX - 90), static_cast<float>(cardY + 162), 180.0f, 48.0f};
    DrawRectangleRounded(sizeBox, 0.25f, 8, Color{22, 32, 51, 255});
    DrawRectangleRoundedLines(sizeBox, 0.25f, 8, Color{56, 189, 248, 255});
    const string sizeLabel = to_string(game.selectedGridSize) + " x " + to_string(game.selectedGridSize);
    const int sizeTextW = MeasureText(sizeLabel.c_str(), 24);
    DrawText(sizeLabel.c_str(), centerX - sizeTextW / 2, cardY + 174, 24, WHITE);

    if (drawStyledButton(Rectangle{static_cast<float>(centerX + 105), static_cast<float>(cardY + 162), 60.0f, 48.0f},
                         "+", Color{51, 65, 85, 255}, game.selectedGridSize < 13)) {
        ++game.selectedGridSize;
    }

    constexpr array<int, 4> presets = {5, 7, 9, 11};
    const int presetStartX = centerX - 215;
    for (size_t i = 0; i < presets.size(); ++i) {
        const int dim = presets[i];
        const string presetText = to_string(dim) + "x" + to_string(dim);
        const Color presetBg = (game.selectedGridSize == dim) ? Color{37, 99, 235, 255} : Color{30, 41, 59, 255};
        const Rectangle presetRect{static_cast<float>(presetStartX + static_cast<int>(i) * 112),
                                   static_cast<float>(cardY + 226), 96.0f, 34.0f};
        if (drawStyledButton(presetRect, presetText.c_str(), presetBg, true)) {
            game.selectedGridSize = dim;
        }
    }

    // Seed input box
    DrawText("Seed:", centerX - 170, cardY + 312, 16, Color{203, 213, 225, 255});
    DrawRectangleRounded(seedBox, 0.22f, 8, Color{15, 23, 42, 255});
    DrawRectangleRoundedLines(seedBox, 0.22f, 8, game.editingSeed ? Color{250, 204, 21, 255} : Color{71, 85, 105, 255});
    const string seedDisplay = game.seedInputStr + (game.editingSeed ? "_" : "");
    DrawText(seedDisplay.c_str(), static_cast<int>(seedBox.x + 12), static_cast<int>(seedBox.y + 9), 18, WHITE);

    const Rectangle randomRect{static_cast<float>(centerX + 62), static_cast<float>(cardY + 302), 115.0f, 36.0f};
    if (drawStyledButton(randomRect, "Randomize", Color{71, 85, 105, 255}, true)) {
        random_device rng;
        game.currentSeed = (rng() % 9000) + 1000;
        game.seedInputStr = to_string(game.currentSeed);
        game.editingSeed = false;
    }

    const string generateBtnText = "Generate & Start " + to_string(game.selectedGridSize) +
                                   "x" + to_string(game.selectedGridSize) + " Map";
    const Rectangle generateRect{static_cast<float>(cardX + 70), static_cast<float>(cardY + 362),
                                 static_cast<float>(cardW - 140), 46.0f};
    if (drawStyledButton(generateRect, generateBtnText.c_str(), Color{22, 163, 74, 255}, true)) {
        const uint32_t parsedSeed = game.parseSeedInput();
        if (game.generateSeededLevel(parsedSeed, game.selectedGridSize, false)) {
            game.inMenu = false;
        }
    }

    const Rectangle fixedMapRect{static_cast<float>(cardX + 70), static_cast<float>(cardY + 422),
                                 static_cast<float>(cardW - 140), 42.0f};
    if (drawStyledButton(fixedMapRect, "Play Fixed Training Map (5x5)", Color{13, 148, 136, 255}, true)) {
        game.loadFixedMap();
        game.inMenu = false;
    }

    if (game.genFailedLast) {
        const int errW = MeasureText(game.genStatusMsg.c_str(), 14);
        DrawText(game.genStatusMsg.c_str(), cardX + (cardW - errW) / 2, cardY + 482, 14, Color{248, 113, 113, 255});
    } else {
        const char* hint = "Tip: Click Seed box to type any integer seed (e.g., 42)";
        const int hintW = MeasureText(hint, 13);
        DrawText(hint, cardX + (cardW - hintW) / 2, cardY + 482, 13, Color{148, 163, 184, 255});
    }

    EndDrawing();
}