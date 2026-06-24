#pragma once

// All tunables for the city-builder game.
namespace GC {

constexpr int  SCREEN_W = 1280, SCREEN_H = 720;
constexpr int  MAP_W = 60, MAP_H = 28, TS = 18;   // 1080 x 504, centered

constexpr long START_COINS = 1500;

// ---- block (lot) grid: click a whole lot to expand, no tile-by-tile painting ----
constexpr int BLK = 3;          // a lot is BLK x BLK tiles
constexpr int BLK_STRIDE = 4;   // BLK + 1 road gutter between lots

// cost to claim/zone one lot (folds in the auto-laid gutter roads)
constexpr int COST_R = 60, COST_C = 160, COST_I = 120, COST_BULLDOZE = 8;

// a zoned tile develops after this many seconds (lots are road-bounded by design)
constexpr float GROW_DELAY = 2.0f;

// per developed building, by zone
constexpr int R_POP = 20, R_INC = 1;
constexpr int C_POP = 6,  C_INC = 14;
constexpr int I_POP = 0,  I_INC = 9;

// population thresholds that unlock Age II / III / IV
constexpr int ERA_POP[3] = { 150, 600, 2000 };

constexpr float TICK = 1.0f;       // income applied each second
constexpr float POPIN = 0.6f;      // building rise animation duration (s)

} // namespace GC
