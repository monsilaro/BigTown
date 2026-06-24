# bigtown

A procedurally-rendered city game in **C++20 / raylib 5.5**. The current runtime (Phase 3,
"Ville Vivante") is a **timeline-driven city-growth visualizer**: a deterministic city builds
itself outward — roads grow in rings, districts auto-specialize, the skyline rises last — and the
**renderer levels up each era** (Age I flat pixels → Age IV cinematic dusk skyline). All art is
procedural; no asset files.

This repo is **handoff-driven**: each `Claude Design` handoff lands a self-contained spec under
`handoffs/`, and the implementation lives in `game/`. Phase 3 replaced Phase 1's harvest sim as
the runtime; Phase-1's A\*-citizen code is kept for regression (`simtest`) and history.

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
│   ├── src/                       ← runtime: CityGen, CityRender, Timeline, main
│   │                                regression-only: World, Pathfind, Buildings, Citizens, TextureGen, sim_test
│   └── build/                     ← CMake build dir (generated, gitignored)
└── docs/
    └── screenshots/               ← phase1.png · phase3-age{1..4}.png (the tier ramp)
```

## Build & run (Windows, MSVC)

```sh
cd game
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
./build/Release/game.exe
```

First configure fetches + builds raylib 5.5 via CMake FetchContent (~3 min, one time).

`game.exe` opens the city-growth timeline (auto-plays ~18 s). **Controls:** `Space` play/pause ·
`R` replay · `←/→` scrub · drag the bottom timeline bar.

## Verify

```sh
cd game
./build/Release/game.exe --shot    # renders Age I–IV PNGs (phase3-age{1..4}.png) then exits
./build/Release/simtest.exe        # Phase-1 regression: citizens harvest+deposit, exit 0 = PASS
```

## Handoff workflow

1. A new design handoff drops its files into `handoffs/handoff-N-<name>/` (its `.dc.html` is the
   canonical reference to port; `README.md` is the summary).
2. Implement in `game/` (extend `src/`).
3. Record what shipped in the handoff's `STATUS.md`.

Shipped so far: handoff-1 (Phase 1 harvest sim, superseded), handoff-2 (Phase 3 "Ville Vivante",
current runtime). The next handoff drops into a new `handoffs/handoff-3-<name>/`.
