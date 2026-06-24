#pragma once

#include "raylib.h"
#include "Tiles.h"
#include "Buildings.h"

// Procedural art: one atlas Texture2D baked at boot (no asset files).
// Layout (px):
//   terrain  row: 5 cells 24x24 at y=0,   x = type*24
//   building row: 3 cells 48x48 at y=24,  x = type*48
//   citizen     : 14x18 at (0, 72)
namespace TextureGen {

constexpr int TERR_CELL = TILE_SIZE;       // 24
constexpr int BLD_CELL  = 2 * TILE_SIZE;   // 48
constexpr int CIT_W = 14, CIT_H = 18;
constexpr int BLD_Y = TERR_CELL;           // 24
constexpr int CIT_Y = TERR_CELL + BLD_CELL;// 72
constexpr int ATLAS_W = 3 * BLD_CELL;      // 144
constexpr int ATLAS_H = CIT_Y + CIT_H;     // 90

Texture2D bake();  // caller owns the texture; UnloadTexture on shutdown.

inline Rectangle srcTerrain(TileType t) {
    return { (float)((int)t * TERR_CELL), 0.0f, (float)TERR_CELL, (float)TERR_CELL };
}
inline Rectangle srcBuilding(BuildingType b) {
    return { (float)((int)b * BLD_CELL), (float)BLD_Y, (float)BLD_CELL, (float)BLD_CELL };
}
inline Rectangle srcCitizen() {
    return { 0.0f, (float)CIT_Y, (float)CIT_W, (float)CIT_H };
}

} // namespace TextureGen
