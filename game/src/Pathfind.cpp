#include "Pathfind.h"
#include "World.h"
#include "Config.h"
#include <queue>
#include <vector>
#include <cstdint>
#include <utility>
#include <algorithm>

namespace Pathfind {

// Reused buffers, keyed by a generation stamp so we never clear the whole grid.
static std::vector<int>      gScore;
static std::vector<int>      cameFrom;
static std::vector<uint32_t> stamp;
static uint32_t              gen = 0;

static void ensureBuffers() {
    const int N = MAP_W * MAP_H;
    if ((int)gScore.size() != N) {
        gScore.assign(N, 0);
        cameFrom.assign(N, -1);
        stamp.assign(N, 0);
    }
}

// Core A*. GoalFn(TileCoord)->bool is the termination test; anchor drives the
// Manhattan heuristic. Returns the path (excluding start, including the goal tile
// reached). `reachable` is set true if a goal was found (path may be empty when
// start already satisfies the goal).
template <class GoalFn>
static std::vector<TileCoord> astar(const World& w, TileCoord start, GoalFn isGoal,
                                    TileCoord anchor, bool& reachable) {
    reachable = false;
    std::vector<TileCoord> path;
    if (!w.isWalkable(start)) return path;
    if (isGoal(start)) { reachable = true; return path; }

    ensureBuffers();
    ++gen;
    const int startIdx = tileIndex(start);
    gScore[startIdx] = 0;
    cameFrom[startIdx] = -1;
    stamp[startIdx] = gen;

    // anchor.x < 0 -> no heuristic (Dijkstra), used when the goal location is unknown.
    auto h = [&](TileCoord c) { return anchor.x < 0 ? 0 : manhattan(c, anchor); };

    using Node = std::pair<int, int>; // (f, idx)
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;
    open.push({ h(start), startIdx });

    const int MAX_EXPAND = MAP_W * MAP_H;
    int expanded = 0;
    int goalIdx = -1;

    static const int DX[4] = { 1, -1, 0, 0 };
    static const int DY[4] = { 0, 0, 1, -1 };

    while (!open.empty()) {
        Node top = open.top(); open.pop();
        int idx = top.second;
        TileCoord cur{ idx % MAP_W, idx / MAP_W };
        if (top.first != gScore[idx] + h(cur)) continue; // stale entry
        if (++expanded > MAX_EXPAND) break;

        if (isGoal(cur)) { goalIdx = idx; reachable = true; break; }

        for (int d = 0; d < 4; ++d) {
            int nx = cur.x + DX[d], ny = cur.y + DY[d];
            if (!w.isWalkable(nx, ny)) continue;
            int ni = tileIndex(nx, ny);
            int ng = gScore[idx] + 1;
            if (stamp[ni] != gen || ng < gScore[ni]) {
                gScore[ni] = ng;
                cameFrom[ni] = idx;
                stamp[ni] = gen;
                open.push({ ng + h({ nx, ny }), ni });
            }
        }
    }

    if (goalIdx < 0) return path;
    for (int i = goalIdx; i != -1 && i != startIdx; i = cameFrom[i])
        path.push_back({ i % MAP_W, i / MAP_W });
    // currently goal..first; reverse to start..goal (start excluded)
    for (int a = 0, b = (int)path.size() - 1; a < b; ++a, --b)
        std::swap(path[a], path[b]);
    return path;
}

std::vector<TileCoord> findPath(const World& w, TileCoord start, TileCoord goal) {
    bool ok = false;
    return astar(w, start, [&](TileCoord c) { return c == goal; }, goal, ok);
}

std::vector<TileCoord> toAdjacentTile(const World& w, TileCoord start, TileCoord target,
                                      bool& reachable) {
    return astar(w, start,
        [&](TileCoord c) { return w.isWalkable(c) && manhattan(c, target) == 1; },
        target, reachable);
}

std::vector<TileCoord> toNearestResource(const World& w, TileCoord start, TileType res,
                                         bool& reachable, TileCoord& outRes) {
    static const int DX[4] = { 1, -1, 0, 0 };
    static const int DY[4] = { 0, 0, 1, -1 };
    outRes = { -1, -1 };
    // anchor = start -> heuristic 0 -> Dijkstra, so the first goal popped is nearest.
    auto isGoal = [&](TileCoord c) {
        if (!w.isWalkable(c)) return false;
        for (int d = 0; d < 4; ++d) {
            int nx = c.x + DX[d], ny = c.y + DY[d];
            if (inBounds(nx, ny) && w.getTile(nx, ny) == res && w.resAmountAt(nx, ny) > 0) {
                outRes = { nx, ny };
                return true;
            }
        }
        return false;
    };
    return astar(w, start, isGoal, start, reachable);
}

std::vector<TileCoord> toAdjacentRect(const World& w, TileCoord start,
                                      int tx, int ty, int bw, int bh, bool& reachable) {
    TileCoord anchor{ tx + bw / 2, ty + bh / 2 };
    auto adj = [&](TileCoord c) {
        bool colSpan = (c.x >= tx && c.x < tx + bw);
        bool rowSpan = (c.y >= ty && c.y < ty + bh);
        bool touch = (colSpan && (c.y == ty - 1 || c.y == ty + bh)) ||
                     (rowSpan && (c.x == tx - 1 || c.x == tx + bw));
        return touch && w.isWalkable(c);
    };
    return astar(w, start, adj, anchor, reachable);
}

} // namespace Pathfind
