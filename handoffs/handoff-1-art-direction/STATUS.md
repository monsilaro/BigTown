# Handoff 1 — Status: SHIPPED

Phase 1 implemented in `game/` per `SPEC.md` + `README.md` (Nordique froid palette).

## Delivered
- **World** — 128×128 noise terrain (FastNoiseLite OpenSimplex2, 3 channels): water / grass /
  forest / stone, depletion → tile conversion, spawn scan.
- **TextureGen** — one atlas `Texture2D` (144×90) baked at boot, no files. `hash`/`vnoise`
  ported 1:1 from the reference `.dc.html` (Math.imul 32-bit). Terrain / building / citizen
  recipes with exact RGB. `TEXTURE_FILTER_POINT`.
- **Pathfind** — 4-dir A*, Manhattan heuristic, reusable buffers; nearest-resource +
  adjacent-tile/rect helpers.
- **Buildings** — Storehouse / Woodcutter / Quarry, 2×2 placement validation + costs (50/30/40 wood).
- **Citizens** — FSM Idle→GoToResource→Harvesting→GoToStore→Depositing, job assignment, A* haul.
- **Camera** — pan (WASD) + wheel zoom toward cursor, clamped.
- **main** — visible-tile culling, HUD (WOOD/STONE/CITIZENS + build pill), build ghost.

## Verified (all 9 acceptance criteria)
- Clean MSVC build, 0 errors. 1280×720 @ 60 FPS.
- `simtest` PASS — citizens A*-path, harvest, deposit; wood 20→130 in 120 s.
- `game --shot` framebuffer screenshot → `docs/screenshots/phase1.png`.

## Deviations from spec (justified)
- Dev machine is Windows + MSVC (spec assumed macOS/Apple Clang). CMake VS2022 generator used.
- `CMakeLists.txt` sets `CMAKE_POLICY_VERSION_MINIMUM 3.5` (CMake 4.x vs raylib's bundled glfw).
- Terrain atlas bakes ONE 24px cell per type at the reference's canonical offsets (water 120,48 /
  grass 216,24 / dirt 312,120 / forest 0,0 / stone 48,96) → pixel-identical to the ref swatches;
  per-spec atlas approach (no per-tile unique baking).
- Added (non-invasive): `src/sim_test.cpp` (headless regression) + `--shot` CLI flag (reliable
  framebuffer capture). Neither affects normal play.

## Out of scope (per spec non-goals — left for later handoffs)
Isometric projection, population growth/food/needs, day-night, per-storehouse inventory,
resource regrowth, save/load, roads, fixed-timestep determinism.
