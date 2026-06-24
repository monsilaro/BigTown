#pragma once

#include <vector>
#include <cstdint>
#include "CityGen.h"
#include "GameConfig.h"

// Expansion is by clickable LOT (a BLK x BLK block bounded by auto-laid roads),
// not tile-by-tile. Tools pick which zone a clicked lot becomes.
enum class Tool : int { ZoneR, ZoneC, ZoneI, Bulldoze, COUNT };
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

    // ---- lot (block) grid ----
    int blocksX() const { return (terr.W + GC::BLK_STRIDE - 1) / GC::BLK_STRIDE; }
    int blocksY() const { return (terr.H + GC::BLK_STRIDE - 1) / GC::BLK_STRIDE; }
    void blockOf(int tileX, int tileY, int& bx, int& by) const { bx = tileX / GC::BLK_STRIDE; by = tileY / GC::BLK_STRIDE; }
    bool blockHasContent(int bx, int by) const;     // any zone/building in the lot
    int  blockBuildable(int bx, int by) const;      // count of buildable tiles in the lot

    // Claim/zone (or bulldoze) a whole lot in one click. Returns true if it changed
    // state (and charged). On failure sets *msg.
    bool applyBlock(Tool tool, int bx, int by, const char** msg);

    void update(float dt);
    float tier() const { return 1.0f + (float)era; }

    bool save(const char* path) const;
    bool load(const char* path);

    static int costOf(Tool t);

private:
    int idx(int x, int y) const { return y * terr.W + x; }
    void blockBounds(int bx, int by, int& x0, int& y0, int& x1, int& y1) const;
    void layGutter(int x, int y);
    bool fitZone(int x, int y, int fw, int fh, Cell zone) const;
    void developTile(int x, int y);
    void clearTile(int x, int y);                   // remove building/zone -> Empty
    void removeBuildingAt(int x, int y);
    void recomputeEra();
};
