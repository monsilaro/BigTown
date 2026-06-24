#pragma once

// All tunable constants live here (SPEC.md §Config.h).

constexpr int   TILE_SIZE   = 24;      // pixels per tile (top-down)
constexpr int   MAP_W       = 128;     // tiles
constexpr int   MAP_H       = 128;
constexpr int   SCREEN_W    = 1280;
constexpr int   SCREEN_H    = 720;
constexpr int   WORLD_SEED  = 2026;

// terrain generation
constexpr float ELEV_FREQ     = 0.02f;
constexpr float WATER_LEVEL   = -0.25f; // GetNoise below this -> water
constexpr float FOREST_FREQ   = 0.06f;
constexpr float FOREST_THRESH = 0.35f;  // dense-forest tiles on land
constexpr float STONE_FREQ    = 0.08f;
constexpr float STONE_THRESH  = 0.60f;

// resources
constexpr int   FOREST_WOOD    = 20;    // wood in one forest tile before depletion
constexpr int   STONE_AMOUNT   = 30;
constexpr int   START_WOOD     = 100;
constexpr int   START_STONE    = 0;
constexpr int   START_CITIZENS = 4;

// citizen behaviour
constexpr float CITIZEN_SPEED  = 3.0f;  // tiles / second
constexpr float HARVEST_TIME   = 1.5f;  // seconds per harvest action
constexpr int   CARRY_CAPACITY = 5;     // units carried before returning
constexpr int   WORKER_SLOTS   = 2;     // workers per harvester building

// camera
constexpr float ZOOM_MIN = 0.4f, ZOOM_MAX = 3.0f, PAN_SPEED = 600.0f;
