#pragma once

// All tunables for the city-builder game.
namespace GC {

constexpr int  SCREEN_W = 1280, SCREEN_H = 720;
constexpr int  MAP_W = 60, MAP_H = 28, TS = 18;   // 1080 x 504, centered

constexpr long START_COINS = 1500;

// placement costs (coins)
constexpr int COST_ROAD = 8, COST_R = 24, COST_C = 60, COST_I = 48, COST_BULLDOZE = 4;

// a zoned tile next to a road develops after this many seconds
constexpr float GROW_DELAY = 2.5f;

// per developed building, by zone
constexpr int R_POP = 20, R_INC = 1;
constexpr int C_POP = 6,  C_INC = 14;
constexpr int I_POP = 0,  I_INC = 9;

// population thresholds that unlock Age II / III / IV
constexpr int ERA_POP[3] = { 150, 600, 2000 };

constexpr float TICK = 1.0f;       // income applied each second
constexpr float POPIN = 0.6f;      // building rise animation duration (s)

} // namespace GC
