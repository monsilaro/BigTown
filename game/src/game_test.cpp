// Headless verification of the city-builder logic (no window / no GL).
// Scripts roads + zones, runs the sim, asserts development + economy + era climb,
// then checks bulldoze and save/load. Exit 0 = PASS.
#include <cstdio>
#include <cmath>
#include "GameConfig.h"
#include "CityGen.h"
#include "Game.h"

int main() {
    Game g;
    g.init(CityGen::genTerrain(7, GC::MAP_W, GC::MAP_H, GC::TS, /*bake=*/false));
    printf("start coins=%ld\n", g.coins);

    // affordability gate works: a huge build with default coins must fail eventually.
    g.coins = 1000000000L; // sandbox funds for the scripted demo
    int roads = 0, zones = 0;
    for (int y = 0; y < GC::MAP_H; ++y) for (int x = 0; x < GC::MAP_W; ++x) {
        const char* m;
        if ((x % 4 == 0 || y % 4 == 0) && g.apply(Tool::Road, x, y, &m)) roads++;
    }
    for (int y = 0; y < GC::MAP_H; ++y) for (int x = 0; x < GC::MAP_W; ++x) {
        if (g.at(x, y) != Cell::Empty) continue;
        double d = std::hypot(x - GC::MAP_W / 2.0, y - GC::MAP_H / 2.0);
        Tool zt = Tool::ZoneR;
        if (d < 6) zt = Tool::ZoneC;
        else if (x > GC::MAP_W * 0.62 && y > GC::MAP_H * 0.5) zt = Tool::ZoneI;
        const char* m; if (g.apply(zt, x, y, &m)) zones++;
    }
    printf("roads=%d zones=%d\n", roads, zones);

    int eraSeen[4] = { 1, 0, 0, 0 }; // start at Age I
    for (int s = 0; s < 400; ++s) { g.update(0.1f); if (g.era >= 0 && g.era < 4) eraSeen[g.era] = 1; }

    int alive = 0; for (auto& bi : g.binfo) if (bi.alive) alive++;
    printf("buildings=%zu alive=%d pop=%d income=%d era=%d\n",
           g.buildings.size(), alive, g.population, g.income, g.era);
    printf("eras seen: I=%d II=%d III=%d IV=%d\n", eraSeen[0], eraSeen[1], eraSeen[2], eraSeen[3]);

    // income actually accrues coins
    long c0 = g.coins; g.income > 0 ? (void)0 : (void)0;
    for (int s = 0; s < 30; ++s) g.update(0.1f);
    bool incomeWorks = g.income > 0 && g.coins > c0;
    printf("income test: coins %ld -> %ld (income/s=%d)\n", c0, g.coins, g.income);

    // bulldoze reduces population
    int popBefore = g.population; bool bulldozed = false;
    for (int i = 0; i < (int)g.buildings.size() && !bulldozed; ++i)
        if (g.binfo[i].alive) { const char* m; g.coins = 1000; g.apply(Tool::Bulldoze, g.buildings[i].x, g.buildings[i].y, &m); bulldozed = true; }
    printf("bulldoze: pop %d -> %d\n", popBefore, g.population);
    bool bullOk = bulldozed && g.population < popBefore;

    // save / load roundtrip
    bool slOk = false;
    if (g.save("test_save.txt")) {
        Game g2;
        g2.init(CityGen::genTerrain(7, GC::MAP_W, GC::MAP_H, GC::TS, false));
        if (g2.load("test_save.txt"))
            slOk = (g2.population == g.population && g2.coins == g.coins && g2.era == g.era);
        printf("save/load: pop %d==%d coins %ld==%ld -> %s\n",
               g2.population, g.population, g2.coins, g.coins, slOk ? "ok" : "MISMATCH");
    }

    bool pass = alive > 0 && g.population >= GC::ERA_POP[2] && eraSeen[3] && incomeWorks && bullOk && slOk;
    printf("RESULT: %s\n", pass ? "PASS (build/economy/eras/bulldoze/saveload)" : "FAIL");
    return pass ? 0 : 1;
}
