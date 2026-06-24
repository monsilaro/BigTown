# bigtown

A top-down city/colony builder in **C++20 / raylib 5.5**. Citizens **A\*-pathfind** to forests
and stone, harvest, and haul resources back to a storehouse. All art is **procedural** — every
texture is baked in code at boot into a single atlas (no asset files).

This repo is **handoff-driven**: each `Claude Design` handoff lands a self-contained spec under
`handoffs/`, and the implementation lives in `game/`.

## Structure

```
bigtown/
├── README.md                      ← you are here
├── handoffs/                      ← design handoffs (specs), one folder each
│   ├── handoff-1-art-direction/   ← Phase 1: art direction + full Phase-1 spec  [SHIPPED]
│   │   ├── README.md              ← art direction (palette + procedural recipes)
│   │   ├── SPEC.md                ← full Phase-1 gameplay/architecture spec
│   │   ├── Planche Reference Visuelle.dc.html  ← interactive visual reference
│   │   ├── support.js             ← runtime the reference HTML needs
│   │   └── STATUS.md              ← what shipped vs the spec
│   └── handoff-2/                 ← next handoff: drop files here (see its README)
├── game/                          ← the implementation
│   ├── CMakeLists.txt
│   ├── external/FastNoiseLite.h   ← vendored single-header noise
│   ├── src/                       ← Config, World, TextureGen, Pathfind, Buildings, Citizens, …
│   └── build/                     ← CMake build dir (generated, gitignored)
└── docs/
    └── screenshots/phase1.png     ← Phase 1, citizens mid-harvest
```

## Build & run (Windows, MSVC)

```sh
cd game
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
./build/Release/game.exe
```

First configure fetches + builds raylib 5.5 via CMake FetchContent (~3 min, one time).

**Controls:** WASD/arrows pan · mouse wheel zoom · `1/2/3` select Storehouse/Woodcutter/Quarry ·
left-click place · right-click or `Esc`/`0` exit build mode.

## Verify

```sh
cd game
./build/Release/simtest.exe        # headless sim: asserts citizens harvest+deposit, exit 0 = PASS
./build/Release/game.exe --shot    # auto-plays ~9s, writes shot.png (real framebuffer), exits
```

## Handoff workflow

1. A new design handoff drops its files into `handoffs/handoff-N-<name>/`.
2. Read the handoff's `SPEC.md` / `README.md` — they are the source of truth.
3. Implement in `game/` (extend `src/`, keep all tuning in `Config.h`).
4. Record what shipped in the handoff's `STATUS.md`.

See `handoffs/handoff-2/README.md` for what the next handoff is expected to cover.
