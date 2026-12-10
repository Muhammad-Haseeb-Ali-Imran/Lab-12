#include "core_relay.hpp"

#include <random>
#include <stack>
#include <string>
#include <vector>

using namespace std;

// Task 5: Seed Parsing & Iterative DFS Maze Carving

uint32_t CoreRelayGame::parseSeedInput() {
    if (seedInputStr.empty()) {
        seedInputStr = to_string(currentSeed);
        return currentSeed;
    }
    try {
        unsigned long val = stoul(seedInputStr);
        currentSeed = static_cast<uint32_t>(val == 0 ? 1 : val);
    } catch (...) {
        currentSeed = 42;
    }
    seedInputStr = to_string(currentSeed);
    return currentSeed;
}

MazeCarveResult CoreRelayGame::carveMazeDFS(int N, mt19937& rng) const {
    MazeCarveResult result;

    int maxOddCoord = ((N - 2) % 2 == 1) ? (N - 2) : (N - 3);
    int roomGridDim = (maxOddCoord + 1) / 2;
    int expectedRooms = roomGridDim * roomGridDim;
    int expectedPassages = expectedRooms - 1;
    int expectedFloors = expectedRooms + expectedPassages;

    vector<vector<Terrain>> grid(N, vector<Terrain>(N, Terrain::Wall));
    vector<vector<bool>> visited(N, vector<bool>(N, false));
    stack<Pos> st;

    grid[1][1] = Terrain::Floor;
    visited[1][1] = true;
    st.push(Pos(1, 1));

    int visitedRooms = 1;
    int carvedPassages = 0;

    const int dr[4] = {-2, 0, 2, 0};
    const int dc[4] = {0, 2, 0, -2};

    while (!st.empty()) {
        Pos cur = st.top();
        vector<int> candidates;
        for (int d = 0; d < 4; ++d) {
            int nr = cur.r + dr[d];
            int nc = cur.c + dc[d];
            if (nr >= 1 && nr <= maxOddCoord && nc >= 1 && nc <= maxOddCoord && !visited[nr][nc]) {
                candidates.push_back(d);
            }
        }

        if (!candidates.empty()) {
            uniform_int_distribution<int> dist(0, static_cast<int>(candidates.size()) - 1);
            int d = candidates[dist(rng)];
            int nr = cur.r + dr[d];
            int nc = cur.c + dc[d];
            int wr = cur.r + dr[d] / 2;
            int wc = cur.c + dc[d] / 2;

            grid[wr][wc] = Terrain::Floor;
            grid[nr][nc] = Terrain::Floor;
            visited[nr][nc] = true;
            visitedRooms++;
            carvedPassages++;
            st.push(Pos(nr, nc));
        } else {
            st.pop();
        }
    }

    result.mazeLvl.rows = N;
    result.mazeLvl.cols = N;
    result.mazeLvl.grid = grid;

    // Verify visited rooms, carved passages, and floor tiles reachable by BFS (Task 5)
    vector<Pos> reachableFromOrigin = getReachableFloors(result.mazeLvl, Pos(1, 1), false);
    result.visitedRooms = visitedRooms;
    result.carvedPassages = carvedPassages;
    result.reachableFloors = static_cast<int>(reachableFromOrigin.size());
    result.valid = (visitedRooms == expectedRooms &&
                    carvedPassages == expectedPassages &&
                    result.reachableFloors == expectedFloors);
    return result;
}
