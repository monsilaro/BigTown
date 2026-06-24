# Handoff 2 "Ville Vivante" — Status: SHIPPED, then made PLAYABLE

Phase 3 implemented in `game/`, then **turned into a real playable game** (user follow-up):
the passive timeline visualizer became a **zoning city-builder**. The renderer + building specs are
reused; the era tier ramp is now an *earned* reward instead of a scrubbed timeline.

## Now a game (city-builder)
- **Loop**: paint roads + R/C/I zones with the mouse → zoned tiles next to a road **develop** into
  buildings → **coins/income** gate growth → **population unlocks the eras** (Age I flat → Age IV
  dusk skyline) → **goal**: reach Age IV Métropole (pop ≥ 2000), then endless.
- **Files**: `Game.h/.cpp` (grid/tools/economy/develop/eras/save-load), `GameConfig.h` (tunables),
  `CityGen` split into `genTerrain` + public building factory (`specFor`/`makeTall`/`Rng`),
  `CityRender::renderGame` (terrain → roads → zone overlays → developed buildings at era tier →
  ambiance), `main.cpp` interactive loop (tools 1-5, drag-build, toolbar, HUD, F5/F9 save/load,
  Space pause, win banner), `game_test.cpp` headless.
- **Controls**: `1` Route · `2` Resid · `3` Comm · `4` Indus · `5` Démolir · left-click/drag build ·
  `F5`/`F9` save/load · `Space` pause.
- **Verified**: `gametest` PASS (develop → 420 buildings, pop 6674, income 1399/s, era 3, bulldoze +
  save/load roundtrip). `game --shot` → `docs/screenshots/game-age{1..4}.png` (same city, the 4 earned
  render tiers). Live loop stable. Phase-1 `simtest` still PASS.

---

## (original Phase 3 visualizer — superseded by the game above)
Ported 1:1 from the `Phase 3 - Ville Vivante.dc.html` reference, CPU-faithful (no shaders).

## Delivered
- **`CityGen` (`src/CityGen.h/.cpp`)** — deterministic generator: mulberry32 PRNG, NF terrain
  (18px tiles, lake/harbor/forest), road rings (irregular spacing, Chebyshev cap, avenue flag),
  auto-zoning (downtown/residential/industrial/agricultural), parcels filled inner-first with
  footprint fitting + district `tBorn` overrides (downtown towers rise last, industrial mid),
  fields + trees. Bakes terrain into one `Texture2D`. Every element carries a `tBorn`.
- **`CityRender` (`src/CityRender.h/.cpp`)** — immediate-mode tiered draw. `tier = 1 + 3t`:
  flat fallback (<1.5) → directional shadow (≥1.6) → south-wall extrusion + AO (>2px) → lit
  windows (≥2.6) → CPU bloom glow (≥3.5) → rim-light (≥3.4); props (`stack`/`chimney`/`antenna`
  with `GetTime()`-driven smoke/blink). Ambiance: gray veil (<1.8), baked radial **vignette**
  (≥2.8), **dusk** vertical gradient (≥3.3). Draw order terrain→fields→roads→tall(baseY)→ambiance.
- **`Timeline` (`src/Timeline.h`)** — `t∈[0,1]` over 18 s, `tier()`, `era()`.
- **`main.cpp`** — Growth runtime: centered hero world `gen(7,58,32,18,0.82)`, HUD (era name+dot,
  tier pips, POP/BUILDS/COINS), bottom scrubber. Controls: Space play/pause · `R` replay ·
  `←/→` scrub · drag the timeline bar. `--shot` renders Age I–IV PNGs.

## Verified
- Clean MSVC build, 0 errors. Live loop stable; vignette (1280×720) + terrain (1044×576) baked.
- `game.exe --shot` → `docs/screenshots/phase3-age{1..4}.png`. Inspected: Age I flat terrain +
  central roads → Age II colorful town + road grid → Age III densifying skyline → Age IV lit
  metropolis with dusk + vignette. Tier ramp confirmed.
- Phase-1 regression green: `simtest.exe` PASS (its sources are untouched).

## Notes / deviations
- Growth **replaces** Phase-1 as the runtime (user decision). Phase-1 sources stay in the repo and
  are still compiled+exercised by the `simtest` target; `game` no longer links them.
- Bloom is CPU-faithful (glow rects), not a GLSL pass (decided). Vignette is a baked radial texture
  (raylib has no radial-gradient primitive); dusk = two stacked `DrawRectangleGradientV`.
- `era()` boundary matches the reference (`t<0.75 ? III : IV`), so the `t=0.75` sample shot reads
  as Age IV.

## Out of scope (reference-only)
Static 4-up tier comparison strip; `localStorage` timeline persistence.
