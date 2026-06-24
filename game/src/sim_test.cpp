// Headless verification of the simulation (no raylib window).
// Places a Storehouse + Woodcutter, seeds citizens, runs the sim tick, and
// asserts that A*-pathing citizens harvest wood and deposit it (global wood rises).
#include <cstdio>
#include <vector>
#include "Config.h"
#include "World.h"
#include "Economy.h"
#include "Buildings.h"
#include "Citizens.h"
#include "Pathfind.h"

// Find a walkable 2x2 footprint outward from (cx,cy) that does NOT cover keepClear
// (so we never build on the tile where citizens stand).
static bool findFootprint(const World& w, int cx, int cy, TileCoord keepClear, int& ox, int& oy) {
    for (int r = 1; r < 60; ++r)
        for (int dy = -r; dy <= r; ++dy)
            for (int dx = -r; dx <= r; ++dx) {
                int x = cx + dx, y = cy + dy;
                if (!canPlace(w, BuildingType::Storehouse, x, y)) continue;
                bool covers = keepClear.x >= x && keepClear.x < x + 2 &&
                              keepClear.y >= y && keepClear.y < y + 2;
                if (covers) continue;
                ox = x; oy = y; return true;
            }
    return false;
}

int main() {
    World world; world.generate(WORLD_SEED);
    TileCoord sp = world.spawnPoint();
    printf("spawn = (%d,%d)\n", sp.x, sp.y);

    // Confirm a forest is reachable from spawn before we rely on it.
    bool reach = false; TileCoord res{ -1, -1 };
    Pathfind::toNearestResource(world, sp, TileType::Forest, reach, res);
    printf("forest reachable from spawn: %s", reach ? "yes" : "no");
    if (reach) printf(" (nearest forest tile (%d,%d))", res.x, res.y);
    printf("\n");

    Economy econ;
    std::vector<Building> buildings;

    int sx, sy, wx, wy;
    bool okS = findFootprint(world, sp.x - 3, sp.y - 3, sp, sx, sy);
    if (okS) placeBuilding(world, buildings, econ, BuildingType::Storehouse, sx, sy);
    // place woodcutter a bit away so its footprint doesn't overlap the storehouse
    bool okW = findFootprint(world, sp.x + 4, sp.y, sp, wx, wy);
    if (okW && !(wx == sx && wy == sy))
        placeBuilding(world, buildings, econ, BuildingType::Woodcutter, wx, wy);

    printf("storehouse placed: %s  woodcutter placed: %s\n", okS ? "yes" : "no",
           (okW && !(wx == sx && wy == sy)) ? "yes" : "no");
    printf("wood after building: %d (start %d, spent on buildings)\n", econ.wood, START_WOOD);
    int woodAfterBuild = econ.wood;

    std::vector<Citizen> citizens; seedCitizens(citizens, world);

    const float dt = 1.0f / 60.0f;
    const int TICKS = 60 * 120; // 120 simulated seconds
    int firstDepositTick = -1;
    for (int t = 0; t < TICKS; ++t) {
        assignJobs(citizens, buildings);
        for (auto& c : citizens) updateCitizen(c, world, buildings, econ, dt);
        if (firstDepositTick < 0 && econ.wood > woodAfterBuild) {
            firstDepositTick = t;
            printf("first wood deposited at tick %d (~%.1fs): wood=%d\n",
                   t, t * dt, econ.wood);
        }
        if (t % (60 * 20) == 0)
            printf("  t=%4d (%3.0fs)  wood=%d stone=%d\n", t, t * dt, econ.wood, econ.stone);
    }

    printf("FINAL wood=%d stone=%d\n", econ.wood, econ.stone);

    bool pass = reach && okS && (econ.wood > woodAfterBuild);
    printf("RESULT: %s\n", pass ? "PASS (citizens harvested + deposited wood)"
                                : "FAIL");
    return pass ? 0 : 1;
}
