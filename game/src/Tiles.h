#pragma once

#include <cstdint>

enum class TileType : uint8_t {
    Water = 0, Grass, Dirt, Forest, StoneDeposit, Count
};

// Walkable (citizens can stand/pass): Grass, Dirt.
// Blocking: Water, Forest, StoneDeposit (path to an ADJACENT walkable tile).
inline bool isWalkableTile(TileType t) {
    return t == TileType::Grass || t == TileType::Dirt;
}
inline bool isResourceTile(TileType t) {
    return t == TileType::Forest || t == TileType::StoneDeposit;
}
