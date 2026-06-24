#pragma once

#include "CityGen.h"

// Phase 3 tiered renderer. Immediate-mode draw of a CityWorld at a given timeline
// position t (tier = 1 + 3t). CPU-faithful to the handoff-2 reference — no shaders.
namespace CityRender {

void init();      // bake the vignette texture (call after InitWindow)
void shutdown();  // free it

// Reveal pop-in factor for an element born at tBorn (reference `pop`).
float popIn(float t, float tBorn);

// Draw the whole world. `now` = milliseconds (GetTime()*1000) for prop animation.
// (offX,offY) centers the world in the window.
void render(const CityGen::CityWorld& w, float t, float tier, float now, int offX, int offY);

} // namespace CityRender
