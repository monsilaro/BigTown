#pragma once

#include <vector>
#include <cstdint>
#include "raylib.h"

// Phase 3 "Ville Vivante" — deterministic city generator.
// World is generated ONCE from a seed; every element carries a `tBorn` and is
// revealed as the timeline t advances. Ported from the handoff-2 reference.
namespace CityGen {

enum class Prop : uint8_t { None, Antenna, Stack, Chimney };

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

} // namespace CityGen
