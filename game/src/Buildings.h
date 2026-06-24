#pragma once

#include <vector>
#include <cstdint>
#include "Economy.h"
#include "Types.h"

class World;

enum class BuildingType : uint8_t { Storehouse, Woodcutter, Quarry, Count };

struct Building {
    BuildingType type;
    int tx = 0, ty = 0;        // top-left tile of footprint
    int w = 2, h = 2;          // footprint in tiles
    ResourceType harvests = ResourceType::Wood; // Woodcutter->Wood, Quarry->Stone (ignored for Storehouse)
    int workers = 0;           // currently assigned citizens
};

inline bool isHarvester(BuildingType t) {
    return t == BuildingType::Woodcutter || t == BuildingType::Quarry;
}

// Build cost in (wood, stone) from the global stockpile.
inline void buildCost(BuildingType t, int& wood, int& stone) {
    stone = 0;
    switch (t) {
        case BuildingType::Storehouse: wood = 50; break;
        case BuildingType::Woodcutter: wood = 30; break;
        case BuildingType::Quarry:     wood = 40; break;
        default:                       wood = 0;  break;
    }
}

// A 2x2 footprint is placeable if fully in-bounds, on walkable terrain, unoccupied.
bool canPlace(const World& w, BuildingType type, int tx, int ty);

// Place a building (assumes canPlace + affordable). Marks footprint occupied, deducts cost.
void placeBuilding(World& w, std::vector<Building>& buildings, Economy& econ,
                   BuildingType type, int tx, int ty);

// Center tile of a building footprint (used as a distance anchor).
inline TileCoord buildingCenter(const Building& b) {
    return { b.tx + b.w / 2, b.ty + b.h / 2 };
}
