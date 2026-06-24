#pragma once

#include "raylib.h"
#include "Config.h"

// A tile coordinate on the grid.
struct TileCoord {
    int x = 0;
    int y = 0;
    bool operator==(const TileCoord& o) const { return x == o.x && y == o.y; }
};

// Flat row-major index into a MAP_W*MAP_H array.
inline int tileIndex(int x, int y) { return y * MAP_W + x; }
inline int tileIndex(TileCoord c)  { return c.y * MAP_W + c.x; }

inline bool inBounds(int x, int y) {
    return x >= 0 && y >= 0 && x < MAP_W && y < MAP_H;
}
inline bool inBounds(TileCoord c) { return inBounds(c.x, c.y); }

// World-pixel center of a tile (used for smooth citizen movement).
inline Vector2 worldCenterOf(TileCoord c) {
    return { c.x * (float)TILE_SIZE + TILE_SIZE * 0.5f,
             c.y * (float)TILE_SIZE + TILE_SIZE * 0.5f };
}

// Tile that a world-pixel position falls in.
inline TileCoord tileAtWorld(Vector2 p) {
    return { (int)(p.x / TILE_SIZE), (int)(p.y / TILE_SIZE) };
}

inline int manhattan(TileCoord a, TileCoord b) {
    int dx = a.x - b.x, dy = a.y - b.y;
    return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
}
