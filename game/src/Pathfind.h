#pragma once

#include <vector>
#include "Types.h"
#include "Tiles.h"

class World;

// 4-directional A* on the walkable grid. Allocation-light: internal buffers are
// reused across calls (single-threaded game).
namespace Pathfind {

// Path from start to goal (excluding start, including goal). Empty if unreachable.
std::vector<TileCoord> findPath(const World& w, TileCoord start, TileCoord goal);

// Path to a walkable tile orthogonally adjacent to a single blocking target tile
// (e.g. a resource). `reachable` is true if such a tile is reachable; the path may
// be empty when the citizen already stands adjacent. Last path element = that tile.
std::vector<TileCoord> toAdjacentTile(const World& w, TileCoord start, TileCoord target,
                                      bool& reachable);

// Path to a walkable tile orthogonally adjacent to any cell of a bw x bh footprint
// at (tx,ty) — e.g. a Storehouse. Same `reachable` semantics.
std::vector<TileCoord> toAdjacentRect(const World& w, TileCoord start,
                                      int tx, int ty, int bw, int bh, bool& reachable);

// Single search to the nearest reachable tile adjacent to a non-depleted resource
// tile of type `res`. On success `reachable` is true and `outRes` is the resource
// tile to work. Path may be empty when already adjacent.
std::vector<TileCoord> toNearestResource(const World& w, TileCoord start, TileType res,
                                         bool& reachable, TileCoord& outRes);

} // namespace Pathfind
