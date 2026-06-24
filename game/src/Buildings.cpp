#include "Buildings.h"
#include "World.h"

bool canPlace(const World& w, BuildingType type, int tx, int ty) {
    (void)type; // all phase-1 buildings are 2x2
    const int bw = 2, bh = 2;
    for (int y = ty; y < ty + bh; ++y) {
        for (int x = tx; x < tx + bw; ++x) {
            if (!inBounds(x, y)) return false;
            // Must sit on walkable terrain (no water/resource), and not on an
            // already-occupied tile.
            if (!isWalkableTile(w.getTile(x, y))) return false;
            if (w.isOccupied(x, y)) return false;
        }
    }
    return true;
}

void placeBuilding(World& w, std::vector<Building>& buildings, Economy& econ,
                   BuildingType type, int tx, int ty) {
    int costW = 0, costS = 0;
    buildCost(type, costW, costS);
    econ.spend(costW, costS);

    Building b;
    b.type = type;
    b.tx = tx; b.ty = ty; b.w = 2; b.h = 2;
    b.harvests = (type == BuildingType::Quarry) ? ResourceType::Stone : ResourceType::Wood;
    b.workers = 0;
    buildings.push_back(b);

    for (int y = ty; y < ty + 2; ++y)
        for (int x = tx; x < tx + 2; ++x)
            w.setOccupied(x, y, true);
}
