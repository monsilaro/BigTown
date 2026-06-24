#pragma once

#include <vector>
#include <cstdint>
#include "raylib.h"

// Phase 3 "Ville Vivante" — deterministic city generator.
// World is generated ONCE from a seed; every element carries a `tBorn` and is
// revealed as the timeline t advances. Ported from the handoff-2 reference.
namespace CityGen {

enum class Prop : uint8_t { None, Antenna, Stack, Chimney };

// mulberry32 PRNG (ported 1:1 from the reference).
struct Rng {
    uint32_t a;
    explicit Rng(uint32_t s) : a(s) {}
    float operator()() {
        a = a + 0x6D2B79F5u;
        uint32_t t = (a ^ (a >> 15)) * (1u | a);
        t = (t + ((t ^ (t >> 7)) * (61u | t))) ^ t;
        return (float)((double)((t ^ (t >> 14))) / 4294967296.0);
    }
};

struct Road  { int x, y; float tBorn; bool av; bool vertical; };
struct Field { int x, y; float tBorn; };

struct Tall {
    bool  isTree;
    int   x, y;
    int   fw, fh;            // footprint (trees: 1x1)
    float height;
    int   roof[3], wall[3], winCol[3];
    int   cap;
    Prop  prop;
    bool  win;
    float tBorn;
    int   baseY;            // (y + fh) * TS — for back-to-front sort
};

struct CityWorld {
    int W = 0, H = 0, TS = 0;
    int cx = 0, cy = 0;
    Texture2D terrain{};     // baked terrain atlas (full world)
    std::vector<Road>  roads;
    std::vector<Field> fields;
    std::vector<Tall>  tall; // buildings + trees, sorted by baseY ascending
};

// Build a world. hero reference = gen(7, 58, 32, 18, 0.82f).
CityWorld gen(uint32_t seed, int W, int H, int TS, float cap);

// Release the baked terrain texture.
void unload(CityWorld& w);

// ---- Game-mode API: terrain-only generation + building factory ----

// Per-tile terrain stored as uint8_t (internal Terr: Grass/Dirt/Water/Forest).
struct Terrain {
    int W = 0, H = 0, TS = 0, cx = 0, cy = 0;
    std::vector<uint8_t> terr;   // size W*H
    Texture2D tex{};             // baked terrain image (id 0 when bake==false)
};

// Terrain grid (lake/harbor/forest), no roads/parcels. bake=false skips the GL
// texture (for headless logic/tests) — call with bake=true after InitWindow.
Terrain genTerrain(uint32_t seed, int W, int H, int TS, bool bake = true);
void    unloadTerrain(Terrain& t);
bool    isBuildable(const Terrain& t, int x, int y);  // Grass or Dirt, in-bounds

// Building factory (reused by the game). district ∈ {downtown,indus,barn,resid}.
struct Spec {
    int fw, fh; float height;
    int roof[3], wall[3], winCol[3];
    int cap; Prop prop; bool win;
};
Spec specFor(const char* district, Rng& r);
Tall makeTall(int x, int y, const Spec& sp, int TS, float tBorn = 0.0f);

} // namespace CityGen
