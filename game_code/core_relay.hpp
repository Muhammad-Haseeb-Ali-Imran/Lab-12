#pragma once

#include "raylib.h"
#include "../relay_support.hpp"

#include <array>
#include <cstdint>
#include <queue>
#include <random>
#include <string>
#include <vector>

// Data Structures and Constants (Task 1)

struct Pos {
    int r;
    int c;

    Pos() : r(-1), c(-1) {}
    Pos(int r_, int c_) : r(r_), c(c_) {}

    bool operator==(const Pos& o) const { return r == o.r && c == o.c; }
    bool operator!=(const Pos& o) const { return !(*this == o); }
};

enum class Terrain {
    Wall,
    Floor,
    Plate,
    Gate,
    Switch,
    Exit
};

enum class CmdType {
    Move,
    Wait
};

struct Command {
    CmdType type;
    Pos target;

    Command() : type(CmdType::Wait), target(-1, -1) {}
    Command(CmdType t, Pos pos) : type(t), target(pos) {}
};

enum class RobotId {
    Engineer = 0,
    Scout = 1,
    Runner = 2
};

struct Robot {
    RobotId id;
    std::string name;
    char symbol;
    Color color;
    Pos startPos;
    Pos pos;
    std::vector<Command> editablePlan;
    std::queue<Command> execQueue;

    Robot()
        : id(RobotId::Engineer), name(""), symbol('?'), color(WHITE),
          startPos(-1, -1), pos(-1, -1) {}

    Robot(RobotId id_, std::string name_, char sym_, Color col_, Pos start_, Pos cur_)
        : id(id_), name(std::move(name_)), symbol(sym_), color(col_),
          startPos(start_), pos(cur_) {}
};

enum class SimStatus {
    Planning,
    Running,
    Paused,
    Won,
    Failed
};

struct EventLog {
    int tick;
    std::string message;
    bool isBlocked;
    Pos blockedTile;

    EventLog() : tick(0), message(""), isBlocked(false), blockedTile(-1, -1) {}
    EventLog(int t, std::string msg, bool blocked = false, Pos bTile = Pos(-1, -1))
        : tick(t), message(std::move(msg)), isBlocked(blocked), blockedTile(bTile) {}
};

struct LevelState {
    int rows;
    int cols;
    std::vector<std::vector<Terrain>> grid;

    Pos platePos;
    Pos gatePos;
    Pos switchPos;
    Pos exitPos;

    Pos initCorePos;
    Pos corePos;
    bool coreCollected;

    Pos cartParkPos;
    Pos cartPos;
    bool cartFrozen;

    bool gateOpen;
    std::array<Robot, 3> robots;

    LevelState()
        : rows(7), cols(7), coreCollected(false), cartFrozen(false), gateOpen(false) {}
};

struct MazeCarveResult {
    LevelState mazeLvl;
    int visitedRooms = 0;
    int carvedPassages = 0;
    int reachableFloors = 0;
    bool valid = false;
};

// Coordinate formatting helpers (e.g., [2][0] -> "A3")
std::string posToCoord(Pos p);
Pos coordToPos(const std::string& s);

// Core Simulation Engine
class CoreRelayGame {
public:
    LevelState initialLevel;
    LevelState current;
    int tick;
    int maxTicks;
    SimStatus status;
    std::string outcomeReason;
    std::vector<EventLog> logs;

    // UI and playback state
    int selectedRobot;
    float stepTimer;
    Pos lastBlockedTile;
    std::string lastBlockedReason;

    // Menu, seed input, and generation tracking
    bool inMenu;
    int selectedGridSize;
    uint32_t currentSeed;
    std::string seedInputStr;
    bool editingSeed;
    int acceptedAttempt;
    std::string genStatusMsg;
    bool genFailedLast;

    explicit CoreRelayGame(bool openMenu = true);

    // Task 1: Level Conversion, Occupancy & BFS Pathfinding
    static LevelState fromRelayLevel(const relay::Level& rLvl);
    bool isOccupied(const LevelState& lvl, Pos p, int ignoreRobotIdx) const;
    std::vector<Pos> findPath(const LevelState& lvl, Pos start, Pos goal,
                              bool blockClosedGate = false, bool ignoreOccupants = true) const;
    std::vector<Pos> getReachableFloors(const LevelState& lvl, Pos start, bool blockClosedGate) const;
    void loadFixedMap();

    // Task 2: Editable Plans & Execution Queue Building
    void loadRelayLevelAndPlans(const relay::Level& rLvl, const relay::Plans& rPlans);
    void loadReferencePlan();
    void loadBrokenDemoPlan();
    Pos getPlannedEndpoint(int robotIdx) const;
    bool appendWaypoint(int robotIdx, Pos goal);
    void appendWait(int robotIdx);
    void clearPlan(int robotIdx);
    void buildExecutionQueues();
    void resetSimulation(bool preservePlans);

    // Task 3: Simulation Tick Execution
    void addLog(int t, const std::string& msg, bool blocked = false, Pos bTile = Pos(-1, -1));
    void printTickStateSummary() const;
    void stepTick(bool printConsole = false);

    // Task 5: Seed Parsing & Iterative DFS Maze Carving
    uint32_t parseSeedInput();
    MazeCarveResult carveMazeDFS(int N, std::mt19937& rng) const;

    // Task 6: Objective Placement & Instructor Replay Validation
    bool generateSeededLevel(uint32_t seed, int gridSize = 7, bool forceReject = false);
};

// Task 4: Console Verification Suite
void runConsoleVerification();

// Task 7: UI Helpers & Start Menu Screen
std::string fitTextEnd(const std::string& text, int fontSize, int maxWidth);
std::string fitTextFront(const std::string& text, int fontSize, int maxWidth);
bool drawStyledButton(Rectangle rect, const char* label, Color bg, bool enabled = true);
void drawPanelCard(Rectangle rect, const char* headerTitle);
void handleSeedTextInput(CoreRelayGame& game, Rectangle seedBox);
void drawStartMenu(CoreRelayGame& game, int screenW, int screenH);

// Task 8: Board Rendering, Route Overlays & Click Planning
Pos handleBoardClickInput(CoreRelayGame& game, Vector2 mousePos,
                          int boardOriginX, int boardOriginY, int maxBoardPx);
void drawHeaderBar(CoreRelayGame& game, int screenW);
void drawGameBoard(CoreRelayGame& game, Pos hoverTile, float pulse,
                   int boardOriginX, int boardOriginY, int maxBoardPx);

// Task 9: Right Panel Controls, Command Queues & Telemetry Diagnostics
void drawRightPanel(CoreRelayGame& game, Vector2 mousePos,
                    int panelX, int panelW, Rectangle panelSeedBox);
