#pragma once

#include <vector>
#include <cstdint>
#include "Tiles.h"
#include "Types.h"

// Terrain grid + generation + walkability + resource bookkeeping.
class World {
public:
    void generate(int seed);

    TileType getTile(int x, int y) const {
        return static_cast<TileType>(tiles[tileIndex(x, y)]);
    }
    void setTile(int x, int y, TileType t) {
        tiles[tileIndex(x, y)] = static_cast<uint8_t>(t);
    }

    bool isOccupied(int x, int y) const { return occupied[tileIndex(x, y)]; }
    void setOccupied(int x, int y, bool v) { occupied[tileIndex(x, y)] = (char)v; }

    // A citizen can stand on / pass through this tile.
    bool isWalkable(int x, int y) const {
        return inBounds(x, y) && isWalkableTile(getTile(x, y)) && !occupied[tileIndex(x, y)];
    }
    bool isWalkable(TileCoord c) const { return isWalkable(c.x, c.y); }

    int  resAmountAt(int x, int y) const { return resAmount[tileIndex(x, y)]; }

    // Remove one unit from a resource tile. Returns the units actually taken (0/1).
    // When a tile depletes it converts (Forest->Grass, StoneDeposit->Dirt).
    int harvestOne(int x, int y);

    TileCoord spawnPoint() const { return spawn; }

private:
    std::vector<uint8_t> tiles;     // TileType per cell
    std::vector<int16_t> resAmount; // remaining units (Forest/StoneDeposit only)
    std::vector<char>    occupied;  // building footprints (std::vector<bool> avoided for refs)
    TileCoord            spawn{ MAP_W / 2, MAP_H / 2 };
};
