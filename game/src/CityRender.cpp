#include "CityRender.h"
#include "Config.h"
#include "Game.h"
#include "GameConfig.h"
#include "raylib.h"
#include <cmath>
#include <vector>
#include <algorithm>

namespace CityRender {

using CityGen::Tall;
using CityGen::Road;
using CityGen::Field;
using CityGen::Prop;

static Texture2D vignette{};

// ---- small helpers ----
static inline void R(float x, float y, float w, float h, Color c) {
    DrawRectangle((int)x, (int)y, (int)w, (int)h, c);
}
static inline void C(float x, float y, float r, Color c) {
    if (r > 0) DrawCircle((int)x, (int)y, r, c);
}
static inline Color rgb(const int a[3]) {
    return Color{ (unsigned char)(a[0] < 0 ? 0 : a[0] > 255 ? 255 : a[0]),
                  (unsigned char)(a[1] < 0 ? 0 : a[1] > 255 ? 255 : a[1]),
                  (unsigned char)(a[2] < 0 ? 0 : a[2] > 255 ? 255 : a[2]), 255 };
}
static inline Color rgb3(int r, int g, int b) {
    return Color{ (unsigned char)r, (unsigned char)g, (unsigned char)b, 255 };
}
static inline Color rgba(int r, int g, int b, double a) {
    int A = (int)(a * 255.0); if (A < 0) A = 0; if (A > 255) A = 255;
    return Color{ (unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)A };
}
static inline float frac(float v) { return v - std::floor(v); }

float popIn(float t, float tBorn) {
    float a = (t - tBorn) / 0.05f;
    if (a <= 0) return 0; if (a >= 1) return 1;
    return 1.0f - (1.0f - a) * (1.0f - a) * (1.0f - a);
}

// ---- ground ----
static void drawField(const Field& f, int TS, float tier, int ox, int oy) {
    float px = ox + f.x * TS, py = oy + f.y * TS;
    R(px, py, TS, TS, rgb3(124, 138, 78));
    for (float y = py + 2; y < py + TS; y += 3) R(px + 1, y, TS - 2, 1, rgb3(106, 119, 66));
    if (tier >= 3) for (float y = py + 1; y < py + TS; y += 3) R(px + 1, y, TS - 2, 1, rgb3(148, 164, 94));
}
static void drawRoad(const Road& r, int TS, float tier, int ox, int oy) {
    float px = ox + r.x * TS, py = oy + r.y * TS;
    R(px, py, TS, TS, tier >= 3 ? rgb3(71, 75, 82) : rgb3(77, 81, 88));
    if (tier >= 2) {
        R(px, py, TS, 1, rgba(0, 0, 0, 0.12)); R(px, py, 1, TS, rgba(0, 0, 0, 0.12));
        if (r.av) {
            Color av = rgba(206, 180, 90, 0.7);
            if (r.vertical) R(px + (TS >> 1), py + 3, 1, TS - 6, av);
            else            R(px + 3, py + (TS >> 1), TS - 6, 1, av);
        }
    }
}
static void drawTree(float px, float py, float k, float tier, float /*now*/) {
    if (k <= 0) return;
    float cx = px + 9, cy = py + 9;
    if (tier >= 1.8f) C(cx + 3, cy + 4, 6 * k, rgba(0, 0, 0, 0.14));
    R(cx - 1, cy, 2, 7, rgb3(74, 58, 44));
    float r = 7 * k;
    C(cx, cy - 1, r, rgb3(53, 107, 84));
    C(cx - r * 0.3f, cy - 1 - r * 0.3f, r * 0.6f, rgb3(62, 125, 98));
    if (tier >= 3) C(cx - r * 0.4f, cy - 1 - r * 0.4f, r * 0.3f, rgba(150, 210, 170, 0.3));
}

// ---- buildings ----
static void drawBuilding(float px, float py, float w, float hT, const Tall& b,
                         float k, float tier, float now) {
    float em = (tier - 1) / 3; if (em < 0) em = 0;
    float extr = b.height * em * k;

    if (tier >= 1.6f && k > 0) {
        float sl = 2 + em * 9;
        R(px + sl, py + sl, w, hT, rgba(0, 0, 0, 0.1 + em * 0.13));
    }
    if (extr > 2) {
        R(px, py + hT - extr, w, extr, rgb(b.wall));
        R(px, py + hT - extr * 0.42f, w, extr * 0.42f, rgba(0, 0, 0, 0.18));
        R(px, py + hT - extr, w, 1, rgba(255, 255, 255, 0.05));
        if (tier >= 2.6f && extr > 10 && b.win) {
            bool glow = tier >= 3.5f;
            float winThresh = (tier >= 3.6f) ? 0.32f : 0.55f;
            for (float yy = py + hT - extr + 4; yy < py + hT - 3; yy += 6)
                for (float xx = px + 3; xx < px + w - 3; xx += 5) {
                    bool lit = frac(std::sin(xx * 12.9f + yy * 4.7f) * 437.0f) > winThresh;
                    if (glow && lit) R(xx - 1.5f, yy - 1.5f, 5, 6, rgba(b.winCol[0], b.winCol[1], b.winCol[2], 0.35));
                    if (lit) R(xx, yy, 2, 3, rgb(b.winCol));
                    else     R(xx, yy, 2, 3, rgba(18, 22, 30, 0.55));
                }
        }
    }
    float ry = py - extr;
    R(px, ry, w, hT, rgb(b.roof));
    if (tier < 1.5f && w > 2 && hT > 2) {
        for (int i = 0; i < 4; ++i)
            R(px + 1 + ((b.x * 7 + i * 5) % (int)(w - 2)),
              ry + 1 + ((b.y * 5 + i * 3) % (int)(hT - 2)), 1, 1, rgba(0, 0, 0, 0.10));
    }
    int ridge[3] = { b.roof[0] + 22, b.roof[1] + 22, b.roof[2] + 20 };
    R(px, ry + (int)(hT) / 2, w, 1, rgb(ridge));
    int border[3] = { b.roof[0] - 30, b.roof[1] - 28, b.roof[2] - 24 };
    DrawRectangleLines((int)px, (int)ry, (int)w, (int)hT, rgb(border));
    if (tier >= 3.4f) { R(px, ry, w, 1, rgba(255, 224, 170, 0.16)); R(px, ry, 1, hT, rgba(255, 224, 170, 0.16)); }

    // props
    if (b.prop == Prop::Stack && tier >= 1.8f) {
        float sx = px + w - 7, sy = ry - 9;
        R(sx, sy, 4, 11, rgb3(54, 54, 60));
        if (tier >= 2.2f) {
            float dr = frac(now * 0.0006f + b.x * 0.3f);
            for (int i = 0; i < 3; ++i)
                C(sx + 2, sy - 4 - i * 6 - dr * 6, 3 + i, rgba(206, 206, 212, 0.4 - i * 0.11));
        }
    } else if (b.prop == Prop::Chimney && tier >= 1.8f) {
        R(px + 4, ry - 4, 3, 4, rgb3(b.roof[0] - 30, b.roof[1] - 28, b.roof[2] - 24));
        if (tier >= 2.4f) C(px + 5, ry - 7, 2, rgba(212, 212, 216, 0.5));
    } else if (b.prop == Prop::Antenna && tier >= 2.6f) {
        float ax = px + (int)(w) / 2;
        R(ax, ry - 12, 1, 12, rgb3(154, 154, 166));
        bool blink = std::sin(now * 0.005f + b.x) > 0;
        if (tier >= 3.5f && blink) C(ax, ry - 13, 3, rgba(255, 90, 74, 0.5));
        R(ax, ry - 13, 1, 2, blink ? rgb3(255, 90, 74) : rgb3(90, 36, 36));
    }
}

// ---- ambiance (post overlays) ----
static void ambiance(float tier) {
    const float sw = SCREEN_W, sh = SCREEN_H;
    if (tier < 1.8f) R(0, 0, sw, sh, rgba(124, 128, 132, 0.14 * (1.8 - tier) / 0.8));
    if (tier >= 2.8f) {
        double A = 0.14 + (tier - 2.8) * 0.18;
        DrawTexture(vignette, 0, 0, rgba(255, 255, 255, A));
    }
    if (tier >= 3.3f) {
        float wgt = (tier - 3.3f) / 0.7f; if (wgt > 1) wgt = 1;
        int splitY = (int)(sh * 0.55f);
        Color top = rgba(58, 40, 92, 0.14 * wgt);
        Color mid = rgba(120, 70, 110, 0.05 * wgt);
        Color bot = rgba(255, 168, 84, 0.08 * wgt);
        DrawRectangleGradientV(0, 0, (int)sw, splitY, top, mid);
        DrawRectangleGradientV(0, splitY, (int)sw, (int)sh - splitY, mid, bot);
    }
}

void init() {
    // baked radial vignette: black, alpha ramps 0 (inner) -> 1 (outer)
    Image img = GenImageColor(SCREEN_W, SCREEN_H, Color{ 0, 0, 0, 0 });
    float cx = SCREEN_W * 0.5f, cy = SCREEN_H * 0.5f;
    float r0 = SCREEN_H * 0.25f, r1 = SCREEN_H * 0.8f;
    for (int y = 0; y < SCREEN_H; ++y)
        for (int x = 0; x < SCREEN_W; ++x) {
            float d = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
            float a = (d - r0) / (r1 - r0);
            if (a < 0) a = 0; if (a > 1) a = 1;
            ImageDrawPixel(&img, x, y, Color{ 0, 0, 0, (unsigned char)(a * 255.0f) });
        }
    vignette = LoadTextureFromImage(img);
    UnloadImage(img);
}
void shutdown() { if (vignette.id) { UnloadTexture(vignette); vignette.id = 0; } }

void render(const CityGen::CityWorld& w, float t, float tier, float now, int ox, int oy) {
    DrawTexture(w.terrain, ox, oy, WHITE);
    for (const auto& f : w.fields) if (f.tBorn <= t) drawField(f, w.TS, tier, ox, oy);
    for (const auto& r : w.roads) if (r.tBorn <= t) drawRoad(r, w.TS, tier, ox, oy);
    for (const auto& o : w.tall) {
        if (o.tBorn > t) continue;
        float k = popIn(t, o.tBorn);
        float px = ox + (float)o.x * w.TS, py = oy + (float)o.y * w.TS;
        if (o.isTree) drawTree(px, py, k, tier, now);
        else          drawBuilding(px, py, (float)o.fw * w.TS, (float)o.fh * w.TS, o, k, tier, now);
    }
    ambiance(tier);
}

// ---- game-mode rendering ----

static void drawRoadCell(int x, int y, int TS, float tier, bool av, int ox, int oy) {
    float px = ox + x * TS, py = oy + y * TS;
    R(px, py, TS, TS, tier >= 3 ? rgb3(71, 75, 82) : rgb3(77, 81, 88));
    if (tier >= 2) {
        R(px, py, TS, 1, rgba(0, 0, 0, 0.12)); R(px, py, 1, TS, rgba(0, 0, 0, 0.12));
        if (av) R(px + 3, py + (TS >> 1), TS - 6, 1, rgba(206, 180, 90, 0.7));
    }
}

static void drawZoneCell(int x, int y, int TS, Cell z, int ox, int oy) {
    float px = ox + x * TS, py = oy + y * TS;
    Color c;
    if (z == Cell::ZoneR) c = rgba(90, 175, 95, 0.34);
    else if (z == Cell::ZoneC) c = rgba(86, 130, 205, 0.34);
    else c = rgba(206, 174, 70, 0.34); // ZoneI
    R(px + 1, py + 1, TS - 2, TS - 2, c);
    // little corner ticks so empty zones read as "pending development"
    R(px + 2, py + 2, 2, 2, rgba(255, 255, 255, 0.25));
}

void renderGame(const Game& g, float now, int ox, int oy) {
    const int W = g.W(), H = g.H(), TS = g.terr.TS;
    const float tier = g.tier();
    DrawTexture(g.terr.tex, ox, oy, WHITE);

    // roads then zone overlays
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        Cell c = g.at(x, y);
        if (c == Cell::Road) drawRoadCell(x, y, TS, tier, (x == g.terr.cx || y == g.terr.cy), ox, oy);
        else if (c == Cell::ZoneR || c == Cell::ZoneC || c == Cell::ZoneI) drawZoneCell(x, y, TS, c, ox, oy);
    }

    // faint outlines on empty claimable lots (so the clickable grid reads)
    for (int by = 0; by < g.blocksY(); ++by) for (int bx = 0; bx < g.blocksX(); ++bx) {
        if (g.blockHasContent(bx, by) || g.blockBuildable(bx, by) == 0) continue;
        int x0 = bx * GC::BLK_STRIDE, y0 = by * GC::BLK_STRIDE;
        int bw = GC::BLK, bh = GC::BLK;
        if (x0 + bw > W) bw = W - x0;
        if (y0 + bh > H) bh = H - y0;
        DrawRectangleLinesEx(Rectangle{ (float)(ox + x0 * TS), (float)(oy + y0 * TS),
                                        (float)(bw * TS), (float)(bh * TS) }, 1, rgba(255, 255, 255, 0.10));
    }

    // developed buildings, back-to-front
    std::vector<int> order;
    order.reserve(g.buildings.size());
    for (int i = 0; i < (int)g.buildings.size(); ++i)
        if (g.binfo[i].alive) order.push_back(i);
    std::sort(order.begin(), order.end(),
              [&](int a, int b) { return g.buildings[a].baseY < g.buildings[b].baseY; });
    for (int i : order) {
        const Tall& b = g.buildings[i];
        float a = g.binfo[i].growT / GC::POPIN; if (a > 1) a = 1; if (a < 0) a = 0;
        float k = 1.0f - (1.0f - a) * (1.0f - a) * (1.0f - a); // easeOut
        float px = ox + (float)b.x * TS, py = oy + (float)b.y * TS;
        drawBuilding(px, py, (float)b.fw * TS, (float)b.fh * TS, b, k, tier, now);
    }

    ambiance(tier);
}

} // namespace CityRender
