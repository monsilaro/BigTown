#include "raylib.h"
#include <cstring>
#include <cmath>

#include "Config.h"
#include "CityGen.h"
#include "CityRender.h"
#include "Timeline.h"

// bigtown — Phase 3 "Ville Vivante": a deterministic city grows along a timeline
// and the renderer levels up each era (Age I flat -> Age IV cinematic dusk skyline).

static Color eraColor(int e) {
    switch (e) {
        case 0:  return Color{ 111, 169,  75, 255 }; // I  Campement
        case 1:  return Color{  94, 140, 196, 255 }; // II Village
        case 2:  return Color{ 212, 169,  58, 255 }; // III Ville
        default: return Color{ 224, 137,  74, 255 }; // IV Metropole
    }
}
static const char* eraName(int e) {
    static const char* N[4] = { "Age I - Campement", "Age II - Village",
                                "Age III - Ville", "Age IV - Metropole" };
    return N[e];
}

static void drawGrowthHUD(const CityGen::CityWorld& w, const Timeline& tl) {
    int builds = 0, pop = 0, downtown = 0;
    for (const auto& o : w.tall)
        if (!o.isTree && o.tBorn <= tl.t) { builds++; pop += o.cap; if (o.cap >= 24) downtown++; }
    int coins = (int)lround((double)tl.t * tl.t * 7200.0 + downtown * 240.0 + pop * 6.0);

    DrawRectangle(0, 0, SCREEN_W, 40, Color{ 14, 17, 20, 224 });
    DrawRectangle(0, 40, SCREEN_W, 1, Color{ 44, 51, 59, 255 });

    int e = tl.era();
    DrawCircle(20, 20, 6, eraColor(e));
    DrawText(eraName(e), 34, 12, 18, RAYWHITE);

    int pipsX = 34 + MeasureText(eraName(e), 18) + 20;
    for (int i = 0; i < 4; ++i)
        DrawRectangle(pipsX + i * 16, 14, 12, 12, i <= e ? eraColor(i) : Color{ 44, 51, 59, 255 });

    const char* stats = TextFormat("POP %d     BUILDS %d     COINS %d", pop, builds, coins);
    DrawText(stats, SCREEN_W - 12 - MeasureText(stats, 18), 12, 18, RAYWHITE);
}

static void renderFrame(const CityGen::CityWorld& hero, const Timeline& tl, float now, int offX, int offY) {
    ClearBackground(BLACK);
    CityRender::render(hero, tl.t, tl.tier(), now, offX, offY);
    drawGrowthHUD(hero, tl);
}

int main(int argc, char** argv) {
    bool shot = (argc > 1 && std::strcmp(argv[1], "--shot") == 0);

    InitWindow(SCREEN_W, SCREEN_H, "bigtown - ville vivante");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    CityRender::init();

    CityGen::CityWorld hero = CityGen::gen(7, 58, 32, 18, 0.82f);
    int offX = (SCREEN_W - hero.W * hero.TS) / 2;
    int offY = (SCREEN_H - hero.H * hero.TS) / 2;

    if (shot) {
        const float ts[4] = { 0.15f, 0.45f, 0.75f, 1.0f };
        for (int i = 0; i < 4; ++i) {
            Timeline tl; tl.t = ts[i]; tl.playing = false;
            for (int f = 0; f < 2; ++f) { // draw twice so the framebuffer is presented
                BeginDrawing(); renderFrame(hero, tl, 1200.0f, offX, offY); EndDrawing();
            }
            TakeScreenshot(TextFormat("phase3-age%d.png", i + 1));
        }
        CityGen::unload(hero); CityRender::shutdown(); CloseWindow();
        return 0;
    }

    const int barX = 120, barW = SCREEN_W - 240, barY = SCREEN_H - 26, barH = 8;
    bool dragging = false;
    Timeline tl;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (IsKeyPressed(KEY_SPACE)) tl.toggle();
        if (IsKeyPressed(KEY_R))     tl.replay();
        if (IsKeyDown(KEY_RIGHT))    tl.scrub(0.3f * dt);
        if (IsKeyDown(KEY_LEFT))     tl.scrub(-0.3f * dt);

        Vector2 m = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            m.y >= barY - 10 && m.y <= barY + barH + 10 && m.x >= barX - 6 && m.x <= barX + barW + 6)
            dragging = true;
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) dragging = false;
        if (dragging) tl.setT((m.x - barX) / (float)barW);

        tl.advance(dt);
        float now = (float)(GetTime() * 1000.0);

        BeginDrawing();
        renderFrame(hero, tl, now, offX, offY);

        // timeline scrubber
        DrawRectangle(barX, barY, barW, barH, Color{ 44, 51, 59, 255 });
        DrawRectangle(barX, barY, (int)(barW * tl.t), barH, eraColor(tl.era()));
        DrawRectangle(barX + (int)(barW * tl.t) - 1, barY - 3, 2, barH + 6, RAYWHITE);
        DrawText(tl.playing ? "PLAYING" : "PAUSED", barX, barY - 18, 12, Color{ 150, 160, 170, 255 });
        DrawText("Space play/pause   R replay   <- -> scrub   drag bar",
                 barX + 70, barY - 18, 12, Color{ 110, 120, 130, 255 });
        DrawFPS(8, SCREEN_H - 24);
        EndDrawing();
    }

    CityGen::unload(hero);
    CityRender::shutdown();
    CloseWindow();
    return 0;
}
