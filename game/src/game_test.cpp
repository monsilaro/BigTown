// Headless verification of the city-builder logic (no window / no GL).
// Claims lots (blocks), runs the sim, asserts development + economy + era climb,
// then checks bulldoze and save/load. Exit 0 = PASS.
#include <cstdio>
#include <cmath>
#include "GameConfig.h"
#include "CityGen.h"
#include "Game.h"

int main() {
    Game g;
    g.init(CityGen::genTerrain(7, GC::MAP_W, GC::MAP_H, GC::TS, /*bake=*/false));
    printf("start coins=%ld  lots=%dx%d\n", g.coins, g.blocksX(), g.blocksY());

    g.coins = 1000000000L; // sandbox funds for the scripted demo
    int claimed = 0;
    for (int by = 0; by < g.blocksY(); ++by)
        for (int bx = 0; bx < g.blocksX(); ++bx) {
            if (g.blockBuildable(bx, by) == 0) continue;
            double d = std::hypot(bx * GC::BLK_STRIDE - GC::MAP_W / 2.0, by * GC::BLK_STRIDE - GC::MAP_H / 2.0);
            Tool zt = Tool::ZoneR;
            if (d < 8) zt = Tool::ZoneC;
            else if (bx * GC::BLK_STRIDE > GC::MAP_W * 0.62 && by * GC::BLK_STRIDE > GC::MAP_H * 0.5) zt = Tool::ZoneI;
            const char* m; if (g.applyBlock(zt, bx, by, &m)) claimed++;
        }
    printf("lots claimed=%d\n", claimed);

    int eraSeen[4] = { 1, 0, 0, 0 };
    for (int s = 0; s < 400; ++s) { g.update(0.1f); if (g.era >= 0 && g.era < 4) eraSeen[g.era] = 1; }

    int alive = 0; for (auto& bi : g.binfo) if (bi.alive) alive++;
    printf("buildings=%zu alive=%d pop=%d income=%d era=%d\n",
           g.buildings.size(), alive, g.population, g.income, g.era);

    long c0 = g.coins;
    for (int s = 0; s < 30; ++s) g.update(0.1f);
    bool incomeWorks = g.income > 0 && g.coins > c0;
    printf("income: %ld -> %ld (+%d/s)\n", c0, g.coins, g.income);

    // bulldoze a claimed lot reduces population
    int popBefore = g.population; bool bulldozed = false;
    for (int by = 0; by < g.blocksY() && !bulldozed; ++by)
        for (int bx = 0; bx < g.blocksX() && !bulldozed; ++bx)
            if (g.blockHasContent(bx, by)) { const char* m; g.coins = 1000; g.applyBlock(Tool::Bulldoze, bx, by, &m); bulldozed = true; }
    printf("bulldoze lot: pop %d -> %d\n", popBefore, g.population);
    bool bullOk = bulldozed && g.population < popBefore;

    bool slOk = false;
    if (g.save("test_save.txt")) {
        Game g2; g2.init(CityGen::genTerrain(7, GC::MAP_W, GC::MAP_H, GC::TS, false));
        if (g2.load("test_save.txt"))
            slOk = (g2.population == g.population && g2.coins == g.coins && g2.era == g.era);
        printf("save/load: pop %d==%d coins %ld==%ld -> %s\n",
               g2.population, g.population, g2.coins, g.coins, slOk ? "ok" : "MISMATCH");
    }

    bool pass = alive > 0 && g.population >= GC::ERA_POP[2] && eraSeen[3] && incomeWorks && bullOk && slOk;
    printf("RESULT: %s\n", pass ? "PASS (lots/economy/eras/bulldoze/saveload)" : "FAIL");
    return pass ? 0 : 1;
}
