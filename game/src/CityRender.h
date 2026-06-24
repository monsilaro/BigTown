#pragma once

#include "CityGen.h"

class Game; // forward decl (game runtime)

// Tiered renderer (CPU-faithful to the handoff-2 reference — no shaders).
namespace CityRender {

void init();      // bake the vignette texture (call after InitWindow)
void shutdown();  // free it

float popIn(float t, float tBorn);

// Phase-3 replay draw of an auto-generated world (kept for reference).
void render(const CityGen::CityWorld& w, float t, float tier, float now, int offX, int offY);

// Game draw: terrain -> roads -> zone overlays -> developed buildings (era tier)
// -> ambiance. `now` = ms (GetTime()*1000) for prop animation; (offX,offY) centers the map.
void renderGame(const Game& g, float now, int offX, int offY);

} // namespace CityRender
