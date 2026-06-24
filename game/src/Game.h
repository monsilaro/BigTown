#pragma once

#include <vector>
#include <cstdint>
#include "CityGen.h"

enum class Tool : int { Road, ZoneR, ZoneC, ZoneI, Bulldoze, COUNT };
enum class Cell : uint8_t { Empty, Road, ZoneR, ZoneC, ZoneI, Building };

struct BInfo {
    int   popAdd = 0;
    int   income = 0;
    float growT  = 0.0f;   // seconds since developed (pop-in animation)
    bool  alive  = true;
};

// City-builder game state + logic. Rendering lives in CityRender; this class is
// GL-free apart from the terrain texture it holds (set bake=false for headless use).
class Game {
public:
    CityGen::Terrain          terr;
    std::vector<Cell>         cell;       // W*H
    std::vector<int>          bidx;       // building index per footprint tile, -1
    std::vector<float>        growTimer;  // per-tile dev timer (zoned + road-adjacent)
    std::vector<CityGen::Tall> buildings;
    std::vector<BInfo>        binfo;      // parallel to buildings
    CityGen::Rng              rng{ 1337u };

    long  coins = 0;
    int   population = 0;
    int   income = 0;       // coins per tick
    int   era = 0;          // 0..3  (Age I..IV)
    bool  won = false;
    float tickAcc = 0.0f;

    int W() const { return terr.W; }
    int H() const { return terr.H; }
    bool inBounds(int x, int y) const { return x >= 0 && y >= 0 && x < terr.W && y < terr.H; }
    Cell at(int x, int y) const { return cell[y * terr.W + x]; }

    void init(CityGen::Terrain&& t);

    // Apply a tool to one tile. Returns true if it changed state (and charged).
    // On failure (e.g. not enough coins) returns false and sets *msg.
    bool apply(Tool tool, int x, int y, const char** msg);

    void update(float dt);
    float tier() const { return 1.0f + (float)era; }

    bool save(const char* path) const;
    bool load(const char* path);

    static int costOf(Tool t);

private:
    int idx(int x, int y) const { return y * terr.W + x; }
    bool roadAdjacent(int x, int y) const;
    bool fitZone(int x, int y, int fw, int fh, Cell zone) const;
    void developTile(int x, int y);
    void removeBuildingAt(int x, int y);
    void recomputeEra();
};
