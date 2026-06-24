# bigtown

A procedurally-rendered **city-builder** in **C++20 / raylib 5.5**. The map is a grid of **lots**;
pick a zone (R/C/I) and **click a lot** to claim it — roads lay themselves around it and the lot
**develops on its own** into buildings. An **economy** (coins + income/tick) gates expansion, and
**population milestones unlock the eras** — so the renderer's glow-up (Age I flat pixels → Age IV
cinematic dusk skyline) is *earned*. **Goal:** reach Age IV Métropole (pop ≥ 2000), then keep
playing. All art is procedural; no asset files.

This repo is **handoff-driven**: each `Claude Design` handoff lands a self-contained spec under
`handoffs/`, and the implementation lives in `game/`. The game grew from Phase 3's "Ville Vivante"
renderer (handoff-2); Phase-1's A\*-citizen sim is kept for regression (`simtest`) and history.

## Structure

```
bigtown/
├── README.md                      ← you are here
├── handoffs/                      ← design handoffs (specs), one folder each
│   ├── handoff-1-art-direction/   ← Phase 1: art direction + Phase-1 spec  [SHIPPED, superseded]
│   │   └── README.md SPEC.md *.dc.html support.js STATUS.md
│   └── handoff-2/                 ← Phase 3 "Ville Vivante": growth + tiered render  [SHIPPED]
│       └── README.md  Phase 3 - Ville Vivante.dc.html  support.js  STATUS.md
├── game/                          ← the implementation
│   ├── CMakeLists.txt
│   ├── external/FastNoiseLite.h   ← vendored single-header noise
│   ├── src/                       ← game: Game, GameConfig, CityGen, CityRender, main, game_test
│   │                                regression-only: World, Pathfind, Buildings, Citizens, TextureGen, sim_test
│   └── build/                     ← CMake build dir (generated, gitignored)
└── docs/
    └── screenshots/               ← phase1.png · phase3-age{1..4}.png · game-age{1..4}.png (earned glow-up)
```

## Build & run (Windows, MSVC)

```sh
cd game
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
./build/Release/game.exe
```

First configure fetches + builds raylib 5.5 via CMake FetchContent (~3 min, one time).

**How to play:** pick a zone — `1` Resid, `2` Comm, `3` Indus, `4` Démolir (or click the toolbar) —
then **click a lot** on the map to claim it (drag to claim several). Roads auto-lay around each lot.
Residential grows population (unlocks eras); commercial/industrial generate income. `F5`/`F9`
save/load, `Space` pause. Reach pop 2000 → **Métropole** (Age IV).

## Verify

```sh
cd game
./build/Release/gametest.exe       # headless: develop + economy + eras + bulldoze + save/load, exit 0 = PASS
./build/Release/game.exe --shot    # renders the city at the 4 era tiers (game-age{1..4}.png) then exits
./build/Release/simtest.exe        # Phase-1 regression: citizens harvest+deposit, exit 0 = PASS
```

## Handoff workflow

1. A new design handoff drops its files into `handoffs/handoff-N-<name>/` (its `.dc.html` is the
   canonical reference to port; `README.md` is the summary).
2. Implement in `game/` (extend `src/`).
3. Record what shipped in the handoff's `STATUS.md`.

Shipped so far: handoff-1 (Phase 1 harvest sim, superseded), handoff-2 (Phase 3 "Ville Vivante",
current runtime). The next handoff drops into a new `handoffs/handoff-3-<name>/`.
