#include "raylib.h"
#include <cstring>
#include <cmath>

#include "GameConfig.h"
#include "CityGen.h"
#include "CityRender.h"
#include "Game.h"

// bigtown — a clickable-lot city-builder. Pick a zone (R/C/I), click a lot to claim
// it; roads lay themselves around it and the lot develops into buildings. Coins/income
// gate growth; population unlocks the eras (Age I flat -> Age IV dusk skyline).
// Goal: reach Age IV Metropole (pop >= 2000).

static const char* TOOL_NAME[4] = { "Zone Resid", "Zone Comm", "Zone Indus", "Demolir" };
static const int   TOOL_COST[4] = { GC::COST_R, GC::COST_C, GC::COST_I, GC::COST_BULLDOZE };

static Color eraColor(int e) {
    switch (e) {
        case 0:  return Color{ 111, 169,  75, 255 };
        case 1:  return Color{  94, 140, 196, 255 };
        case 2:  return Color{ 212, 169,  58, 255 };
        default: return Color{ 224, 137,  74, 255 };
    }
}
static const char* eraName(int e) {
    static const char* N[4] = { "Age I - Campement", "Age II - Village",
                                "Age III - Ville", "Age IV - Metropole" };
    return N[e];
}

static void drawHUD(const Game& g, Tool tool, const char* toast, float toastT) {
    DrawRectangle(0, 0, GC::SCREEN_W, 44, Color{ 14, 17, 20, 230 });
    DrawRectangle(0, 44, GC::SCREEN_W, 1, Color{ 44, 51, 59, 255 });

    DrawText(TextFormat("$ %ld", g.coins), 14, 8, 22, Color{ 232, 206, 120, 255 });
    DrawText(TextFormat("+%d/s", g.income), 14, 30, 12, Color{ 150, 200, 150, 255 });
    DrawText(TextFormat("POP %d", g.population), 150, 12, 20, RAYWHITE);

    int e = g.era;
    const char* prog = e < 3
        ? TextFormat("%d / %d -> Age %s", g.population, GC::ERA_POP[e], e == 0 ? "II" : e == 1 ? "III" : "IV")
        : "MAX";
    DrawText(prog, 150, 30, 12, Color{ 150, 160, 170, 255 });

    int ex = 360;
    DrawCircle(ex, 22, 6, eraColor(e));
    DrawText(eraName(e), ex + 14, 12, 18, RAYWHITE);
    int pipsX = ex + 14 + MeasureText(eraName(e), 18) + 16;
    for (int i = 0; i < 4; ++i)
        DrawRectangle(pipsX + i * 16, 14, 12, 12, i <= e ? eraColor(i) : Color{ 44, 51, 59, 255 });

    const char* ts = TextFormat("Outil: %s  ($%d)", TOOL_NAME[(int)tool], TOOL_COST[(int)tool]);
    DrawText(ts, GC::SCREEN_W - 14 - MeasureText(ts, 18), 12, 18, Color{ 200, 210, 220, 255 });

    if (toast && toastT > 0)
        DrawText(toast, GC::SCREEN_W / 2 - MeasureText(toast, 20) / 2, 54, 20,
                 Color{ 235, 120, 110, (unsigned char)(255 * (toastT > 1 ? 1 : toastT)) });
}

static void toolbarBtn(int i, int* x, int* y, int* w, int* h, int toolbarY) {
    *w = 170; *h = 46; int gap = 12, bx = 100;
    *x = bx + i * (*w + gap); *y = toolbarY + 14;
}
static void drawToolbar(Tool tool, int toolbarY) {
    DrawRectangle(0, toolbarY, GC::SCREEN_W, GC::SCREEN_H - toolbarY, Color{ 14, 17, 20, 235 });
    DrawRectangle(0, toolbarY, GC::SCREEN_W, 1, Color{ 44, 51, 59, 255 });
    for (int i = 0; i < 4; ++i) {
        int x, y, w, h; toolbarBtn(i, &x, &y, &w, &h, toolbarY);
        bool sel = (int)tool == i;
        DrawRectangle(x, y, w, h, sel ? Color{ 46, 64, 44, 255 } : Color{ 28, 33, 40, 255 });
        DrawRectangleLines(x, y, w, h, sel ? Color{ 111, 169, 75, 255 } : Color{ 60, 68, 78, 255 });
        DrawText(TextFormat("%d %s", i + 1, TOOL_NAME[i]), x + 10, y + 7, 16, RAYWHITE);
        DrawText(TextFormat("$%d / lot", TOOL_COST[i]), x + 10, y + 27, 14, Color{ 200, 180, 120, 255 });
    }
    int x, y, w, h; toolbarBtn(4, &x, &y, &w, &h, toolbarY);
    DrawText("clic = claim un lot (glisse pour plusieurs)", x, toolbarY + 16, 14, Color{ 130, 140, 150, 255 });
    DrawText("F5 sauver   F9 charger   Espace pause", x, toolbarY + 36, 14, Color{ 110, 120, 130, 255 });
}

int main(int argc, char** argv) {
    bool shot = (argc > 1 && std::strcmp(argv[1], "--shot") == 0);

    InitWindow(GC::SCREEN_W, GC::SCREEN_H, "bigtown - city builder");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    CityRender::init();

    Game game;
    game.init(CityGen::genTerrain(7, GC::MAP_W, GC::MAP_H, GC::TS, /*bake=*/true));

    const int offX = (GC::SCREEN_W - GC::MAP_W * GC::TS) / 2;
    const int offY = 48;
    const int toolbarY = offY + GC::MAP_H * GC::TS + 6;

    if (shot) {
        game.coins = 1000000000L;
        for (int by = 0; by < game.blocksY(); ++by)
            for (int bx = 0; bx < game.blocksX(); ++bx) {
                if (game.blockBuildable(bx, by) == 0) continue;
                double cxb = bx * GC::BLK_STRIDE - GC::MAP_W / 2.0, cyb = by * GC::BLK_STRIDE - GC::MAP_H / 2.0;
                double d = std::hypot(cxb, cyb);
                Tool zt = Tool::ZoneR;
                if (d < 8) zt = Tool::ZoneC;
                else if (bx * GC::BLK_STRIDE > GC::MAP_W * 0.62 && by * GC::BLK_STRIDE > GC::MAP_H * 0.5) zt = Tool::ZoneI;
                const char* m; game.applyBlock(zt, bx, by, &m);
            }
        for (int s = 0; s < 220; ++s) game.update(0.1f);
        auto cap = [&](int n) {
            for (int f = 0; f < 2; ++f) {
                BeginDrawing(); ClearBackground(BLACK);
                CityRender::renderGame(game, 1200.0f, offX, offY);
                drawHUD(game, Tool::ZoneR, nullptr, 0);
                EndDrawing();
            }
            TakeScreenshot(TextFormat("game-age%d.png", n));
        };
        for (int i = 1; i <= 4; ++i) { game.era = i - 1; cap(i); }
        CityGen::unloadTerrain(game.terr); CityRender::shutdown(); CloseWindow();
        return 0;
    }

    Tool tool = Tool::ZoneR;
    bool paused = false;
    const char* toast = nullptr; float toastT = 0;
    float wonBanner = 0; bool wonLatched = false;
    int lastBx = -1, lastBy = -1; // drag de-dupe

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        if (IsKeyPressed(KEY_ONE))   tool = Tool::ZoneR;
        if (IsKeyPressed(KEY_TWO))   tool = Tool::ZoneC;
        if (IsKeyPressed(KEY_THREE)) tool = Tool::ZoneI;
        if (IsKeyPressed(KEY_FOUR))  tool = Tool::Bulldoze;
        if (IsKeyPressed(KEY_SPACE)) paused = !paused;
        if (IsKeyPressed(KEY_F5)) { if (game.save("bigtown_save.txt")) { toast = "Sauvegarde"; toastT = 1.5f; } }
        if (IsKeyPressed(KEY_F9)) { if (game.load("bigtown_save.txt")) { toast = "Charge"; toastT = 1.5f; } }

        Vector2 m = GetMousePosition();

        // toolbar click
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && m.y >= toolbarY) {
            for (int i = 0; i < 4; ++i) {
                int x, y, w, h; toolbarBtn(i, &x, &y, &w, &h, toolbarY);
                if (m.x >= x && m.x <= x + w && m.y >= y && m.y <= y + h) tool = (Tool)i;
            }
        }

        bool overMap = m.x >= offX && m.x < offX + GC::MAP_W * GC::TS &&
                       m.y >= offY && m.y < offY + GC::MAP_H * GC::TS;
        int hbx = -1, hby = -1;
        if (overMap) {
            int tx = (int)((m.x - offX) / GC::TS), ty = (int)((m.y - offY) / GC::TS);
            game.blockOf(tx, ty, hbx, hby);
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { lastBx = lastBy = -1; }
        if (overMap && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !(hbx == lastBx && hby == lastBy)) {
            const char* msg = nullptr;
            if (!game.applyBlock(tool, hbx, hby, &msg) && msg) { toast = msg; toastT = 1.6f; }
            lastBx = hbx; lastBy = hby;
        }

        if (!paused) game.update(dt);
        if (game.won && !wonLatched) { wonLatched = true; wonBanner = 5.0f; }
        if (toastT > 0) toastT -= dt;
        if (wonBanner > 0) wonBanner -= dt;
        float now = (float)(GetTime() * 1000.0);

        BeginDrawing();
        ClearBackground(BLACK);
        CityRender::renderGame(game, now, offX, offY);

        // hovered-lot highlight
        if (overMap && hbx >= 0) {
            int x0 = hbx * GC::BLK_STRIDE, y0 = hby * GC::BLK_STRIDE;
            int bw = GC::BLK, bh = GC::BLK;
            if (x0 + bw > GC::MAP_W) bw = GC::MAP_W - x0;
            if (y0 + bh > GC::MAP_H) bh = GC::MAP_H - y0;
            bool ok = game.coins >= Game::costOf(tool) &&
                      (tool == Tool::Bulldoze ? game.blockHasContent(hbx, hby) : game.blockBuildable(hbx, hby) > 0);
            Color gc = ok ? Color{ 110, 230, 120, 70 } : Color{ 230, 90, 80, 70 };
            Rectangle rr{ (float)(offX + x0 * GC::TS), (float)(offY + y0 * GC::TS),
                          (float)(bw * GC::TS), (float)(bh * GC::TS) };
            DrawRectangleRec(rr, gc);
            DrawRectangleLinesEx(rr, 2, ColorAlpha(ok ? Color{ 120, 240, 130, 255 } : Color{ 240, 100, 90, 255 }, 0.9f));
        }

        drawHUD(game, tool, toast, toastT);
        drawToolbar(tool, toolbarY);
        if (paused) DrawText("PAUSE", GC::SCREEN_W / 2 - 30, offY + 8, 22, Color{ 230, 210, 120, 230 });

        if (wonBanner > 0) {
            int bw = 560, bh = 90, x = GC::SCREEN_W / 2 - bw / 2, y = 220;
            DrawRectangle(x, y, bw, bh, Color{ 14, 17, 20, 235 });
            DrawRectangleLines(x, y, bw, bh, Color{ 224, 137, 74, 255 });
            DrawText("METROPOLE ATTEINTE !", x + 40, y + 18, 34, Color{ 240, 200, 120, 255 });
            DrawText("La ville a atteint l'Age IV. Continue en mode libre.", x + 40, y + 58, 16, RAYWHITE);
        }
        DrawFPS(8, GC::SCREEN_H - 22);
        EndDrawing();
    }

    CityGen::unloadTerrain(game.terr);
    CityRender::shutdown();
    CloseWindow();
    return 0;
}
