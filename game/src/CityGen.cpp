#include "CityGen.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <array>
#include <string_view>

namespace CityGen {

// Rng (mulberry32) now lives in CityGen.h so the game can hold one.

// ---- value noise (same form as Phase 1) ----
static uint32_t hashu(int x, int y, int s) {
    int64_t hh = (int64_t)x * 374761393LL + (int64_t)y * 668265263LL + (int64_t)s * 1442695040LL;
    uint32_t h = (uint32_t)((uint64_t)hh & 0xFFFFFFFFull);
    h = (h ^ (h >> 13)) * 1274126177u;
    h = h ^ (h >> 16);
    return h;
}
static float fhash(int x, int y, int s) { return (float)((double)hashu(x, y, s) / 4294967295.0); }
static float vnoise(double x, double y, int s) {
    double xi = std::floor(x), yi = std::floor(y), xf = x - xi, yf = y - yi;
    double u = xf * xf * (3 - 2 * xf), v = yf * yf * (3 - 2 * yf);
    int ix = (int)xi, iy = (int)yi;
    double a = fhash(ix, iy, s), b = fhash(ix + 1, iy, s);
    double c = fhash(ix, iy + 1, s), d = fhash(ix + 1, iy + 1, s);
    return (float)(a * (1 - u) * (1 - v) + b * u * (1 - v) + c * (1 - u) * v + d * u * v);
}
static int cl(double v) { return v < 0 ? 0 : v > 255 ? 255 : (int)v; }

// ---- Nordique froid terrain (18px tiles, reference lines 151-160) ----
enum class Terr : uint8_t { Grass, Dirt, Water, Forest };

static void terrainColor(Terr t, int gx, int gy, int& or_, int& og, int& ob) {
    static const int water[3] = { 34, 70, 116 }, grass[3] = { 82, 126, 98 },
                     dirt[3]  = { 104, 98, 88 }, canopy[3] = { 40, 88, 74 };
    double r = 0, g = 0, b = 0;
    auto bj = [&](const int base[3], double amp, double& R, double& G, double& B) {
        double n = vnoise(gx * 0.13, gy * 0.13, 11), j = (n - 0.5) * 2 * amp;
        R = base[0] + j; G = base[1] + j; B = base[2] + j;
        double sp = vnoise(gx * 0.85, gy * 0.85, 7);
        if (sp < 0.07) { R -= 20; G -= 20; B -= 10; }
    };
    if (t == Terr::Water) {
        r = water[0]; g = water[1]; b = water[2];
        double n = vnoise(gx * 0.15, gy * 0.15, 11), j = (n - 0.5) * 2 * 10;
        r += j; g += j; b += j;
        if (vnoise(gx * 0.22, gy * 0.16, 5) > 0.72) { r += 20; g += 28; b += 32; }
    } else if (t == Terr::Dirt) {
        bj(dirt, 13, r, g, b);
    } else if (t == Terr::Forest) {
        bj(grass, 13, r, g, b);
        int lx = ((gx % 18) + 18) % 18, ly = ((gy % 18) + 18) % 18;
        double cx = 9, cy = 9, dist = std::hypot(lx - cx, ly - cy);
        double rad = 6 + (vnoise(gx * 0.5, gy * 0.5, 3) - 0.5) * 3;
        if (dist < rad) {
            double cn = vnoise(gx * 0.3, gy * 0.3, 9), cj = (cn - 0.5) * 2 * 10;
            r = canopy[0] + cj; g = canopy[1] + cj; b = canopy[2] + cj;
            if (dist > rad - 1.5) { r -= 14; g -= 16; b -= 14; }
        }
    } else {
        bj(grass, 13, r, g, b);
    }
    or_ = cl(r); og = cl(g); ob = cl(b);
}

// ---- zoning + building specs ----
static const char* zone(int x, int y, int cx, int cy, double maxD) {
    double dx = x - cx, dy = y - cy, d = std::hypot(dx, dy), ang = std::atan2(dy, dx);
    if (d < maxD * 0.16) return "downtown";
    if (d > maxD * 0.62) return "agri";
    if (ang > -0.5 && ang < 0.8 && d < maxD * 0.58) return "indus";
    return "resid";
}

// Spec now lives in CityGen.h (public building factory).

static void setc(int d[3], int a, int b, int c) { d[0] = a; d[1] = b; d[2] = c; }
static void jit(int out[3], const int base[3], Rng& r, double amp) {
    double j = (r() - 0.5) * 2 * amp;
    out[0] = (int)(base[0] + j); out[1] = (int)(base[1] + j); out[2] = (int)(base[2] + j);
}

// district ∈ {downtown,indus,barn,resid}. r() call order matches the reference exactly.
Spec specFor(const char* d, Rng& r) {
    Spec s{};
    auto pick2 = [&](const int (*arr)[2], int n, int& a, int& b) {
        int i = (int)std::floor(r() * n); a = arr[i][0]; b = arr[i][1];
    };
    if (std::string_view(d) == "downtown") {
        bool fin = r() < 0.5;
        static const int FP[3][2] = { {2,2},{3,3},{2,3} };
        pick2(FP, 3, s.fw, s.fh);
        s.height = 34 + r() * 50 + s.fw * 4;
        int gold[3] = { 196,168,86 }, glass[3] = { 74,100,128 };
        jit(s.roof, fin ? gold : glass, r, 10);
        if (fin) setc(s.wall, 66, 60, 48); else setc(s.wall, 54, 66, 84);
        setc(s.winCol, 244, 214, 130); s.cap = 24;
        s.prop = (r() < 0.5) ? Prop::Antenna : Prop::None; s.win = true;
        return s;
    }
    if (std::string_view(d) == "indus") {
        static const int FP[4][2] = { {2,3},{3,2},{3,3},{2,2} };
        pick2(FP, 4, s.fw, s.fh);
        s.height = 16 + r() * 10;
        static const int RF[3][3] = { {100,104,112},{122,92,78},{108,110,116} };
        int ri = (int)std::floor(r() * 3);
        jit(s.roof, RF[ri], r, 10);
        setc(s.wall, 82, 86, 92); setc(s.winCol, 188, 196, 150);
        s.cap = 0; s.prop = Prop::Stack; s.win = true;
        return s;
    }
    if (std::string_view(d) == "barn") {
        s.fw = (r() < 0.5) ? 2 : 1; s.fh = 1; s.height = 12;
        int br[3] = { 150,62,50 }; jit(s.roof, br, r, 10);
        setc(s.wall, 120, 96, 70); setc(s.winCol, 232, 200, 120);
        s.cap = 0; s.prop = Prop::None; s.win = false;
        return s;
    }
    // resid
    static const int FP[5][2] = { {1,1},{2,1},{1,2},{2,2},{2,2} };
    pick2(FP, 5, s.fw, s.fh);
    s.height = 13 + r() * 13;
    static const int RF[6][3] = { {176,87,60},{79,111,156},{150,100,72},
                                  {112,122,136},{126,144,98},{156,120,80} };
    int ri = (int)std::floor(r() * 6);
    jit(s.roof, RF[ri], r, 9);
    setc(s.wall, 104, 108, 116); setc(s.winCol, 234, 202, 124);
    s.cap = 5; s.prop = (r() < 0.45) ? Prop::Chimney : Prop::None; s.win = true;
    return s;
}

Tall makeTall(int x, int y, const Spec& sp, int TS, float tb) {
    Tall b{};
    b.isTree = false; b.x = x; b.y = y; b.fw = sp.fw; b.fh = sp.fh;
    b.height = sp.height;
    for (int i = 0; i < 3; ++i) { b.roof[i] = sp.roof[i]; b.wall[i] = sp.wall[i]; b.winCol[i] = sp.winCol[i]; }
    b.cap = sp.cap; b.prop = sp.prop; b.win = sp.win;
    b.tBorn = std::min(tb, 0.98f);
    b.baseY = (y + sp.fh) * TS;
    return b;
}

CityWorld gen(uint32_t seed, int W, int H, int TS, float cap) {
    Rng r(seed);
    CityWorld world; world.W = W; world.H = H; world.TS = TS;
    int cx = W >> 1, cy = H >> 1;
    world.cx = cx; world.cy = cy;
    double maxD = std::hypot((double)cx, (double)cy);

    // ---- terrain (no r() use) ----
    std::vector<Terr> terr(W * H, Terr::Grass);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        Terr t = Terr::Grass;
        double lakeR = W * 0.1 + (vnoise(x * 0.3, y * 0.3, 2) - 0.5) * 3;
        bool lake = std::hypot(x - W * 0.12, y - H * 0.2) < lakeR;
        bool harbor = x > W * 0.84 && y > H * 0.72;
        if (lake || harbor) t = Terr::Water;
        else {
            double d = std::hypot((double)(x - cx), (double)(y - cy));
            if (d > maxD * 0.66 && vnoise(x * 0.3, y * 0.3, 5) > 0.5) t = Terr::Forest;
        }
        terr[y * W + x] = t;
    }
    auto buildable = [&](int x, int y) {
        if (x < 0 || y < 0 || x >= W || y >= H) return false;
        Terr t = terr[y * W + x];
        return t == Terr::Grass || t == Terr::Dirt;
    };

    // ---- roads: irregular ring spacing ----
    std::vector<char> isCol(W, 0), isRow(H, 0);
    isCol[cx] = 1; isRow[cy] = 1;
    { int p = cx; while (p > 2) { p -= 3 + (int)std::floor(r() * 4); if (p >= 0) isCol[p] = 1; } }
    { int p = cx; while (p < W - 2) { p += 3 + (int)std::floor(r() * 4); if (p < W) isCol[p] = 1; } }
    { int p = cy; while (p > 2) { p -= 3 + (int)std::floor(r() * 4); if (p >= 0) isRow[p] = 1; } }
    { int p = cy; while (p < H - 2) { p += 3 + (int)std::floor(r() * 4); if (p < H) isRow[p] = 1; } }

    std::vector<char> road(W * H, 0);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        double dCheb = std::max(std::abs(x - cx), std::abs(y - cy));
        if (dCheb > maxD * cap) continue;
        bool isV = isCol[x], isH = isRow[y];
        if ((isV || isH) && buildable(x, y)) {
            road[y * W + x] = 1;
            Road rd;
            rd.x = x; rd.y = y;
            rd.tBorn = (float)((std::hypot((double)(x - cx), (double)(y - cy)) / maxD) * 0.78 + r() * 0.04);
            rd.av = (x == cx || y == cy);
            rd.vertical = isV;
            world.roads.push_back(rd);
        }
    }

    // ---- parcels: inner tiles fill first ----
    std::vector<char> occ(W * H, 0);
    std::vector<std::array<double, 3>> tiles; // x, y, dist
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        if (buildable(x, y) && !road[y * W + x])
            tiles.push_back({ (double)x, (double)y, std::hypot((double)(x - cx), (double)(y - cy)) });
    std::stable_sort(tiles.begin(), tiles.end(),
                     [](const std::array<double,3>& a, const std::array<double,3>& b) { return a[2] < b[2]; });

    auto nearRoad = [&](int x, int y) {
        return (x > 0 && road[y * W + (x - 1)]) || (x < W - 1 && road[y * W + (x + 1)]) ||
               (y > 0 && road[(y - 1) * W + x]) || (y < H - 1 && road[(y + 1) * W + x]);
    };
    auto fits = [&](int x, int y, int fw, int fh) {
        for (int dy = 0; dy < fh; ++dy) for (int dx = 0; dx < fw; ++dx) {
            int xx = x + dx, yy = y + dy;
            if (!buildable(xx, yy) || (xx < W && yy < H && road[yy * W + xx]) ||
                (xx < W && yy < H && occ[yy * W + xx])) return false;
        }
        return true;
    };
    auto place = [&](int x, int y, int fw, int fh) {
        for (int dy = 0; dy < fh; ++dy) for (int dx = 0; dx < fw; ++dx) occ[(y + dy) * W + (x + dx)] = 1;
    };

    std::vector<Tall> builds, trees;
    for (auto& tl : tiles) {
        int x = (int)tl[0], y = (int)tl[1]; double d = tl[2];
        if (occ[y * W + x]) continue;
        const char* z = zone(x, y, cx, cy, maxD);
        float tb0 = (float)((d / maxD) * 0.74 + 0.03 + r() * 0.05);

        if (std::string_view(z) == "agri") {
            if (!nearRoad(x, y) && r() < 0.5) {
                world.fields.push_back({ x, y, tb0 }); occ[y * W + x] = 1; continue;
            }
            if (nearRoad(x, y) && r() < 0.14) {
                Spec sp = specFor("barn", r);
                if (fits(x, y, sp.fw, sp.fh)) { place(x, y, sp.fw, sp.fh); builds.push_back(makeTall(x, y, sp, TS, tb0)); continue; }
            }
            world.fields.push_back({ x, y, tb0 }); occ[y * W + x] = 1; continue;
        }
        if (!nearRoad(x, y)) {
            bool resORdown = (std::string_view(z) == "resid" || std::string_view(z) == "downtown");
            if (resORdown && r() < 0.05) {
                Tall t{}; t.isTree = true; t.x = x; t.y = y; t.fw = 1; t.fh = 1;
                t.tBorn = tb0; t.baseY = (y + 1) * TS;
                trees.push_back(t); occ[y * W + x] = 1;
            }
            continue;
        }
        Spec sp = specFor(z, r);
        if (!fits(x, y, sp.fw, sp.fh)) { sp.fw = 1; sp.fh = 1; if (!fits(x, y, 1, 1)) continue; }
        place(x, y, sp.fw, sp.fh);
        float tb = tb0;
        if (std::string_view(z) == "downtown") tb = (float)(0.72 + r() * 0.25);
        else if (std::string_view(z) == "indus") tb = std::max(tb0, (float)(0.42 + r() * 0.18));
        builds.push_back(makeTall(x, y, sp, TS, tb));
    }

    // ---- tall list (buildings + trees), back-to-front ----
    world.tall = builds;
    world.tall.insert(world.tall.end(), trees.begin(), trees.end());
    std::stable_sort(world.tall.begin(), world.tall.end(),
                     [](const Tall& a, const Tall& b) { return a.baseY < b.baseY; });

    // ---- bake terrain texture ----
    Image img = GenImageColor(W * TS, H * TS, BLACK);
    for (int py = 0; py < H * TS; ++py) for (int px = 0; px < W * TS; ++px) {
        int tx = px / TS, ty = py / TS;
        int cr, cg, cb; terrainColor(terr[ty * W + tx], px, py, cr, cg, cb);
        ImageDrawPixel(&img, px, py, Color{ (unsigned char)cr, (unsigned char)cg, (unsigned char)cb, 255 });
    }
    world.terrain = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(world.terrain, TEXTURE_FILTER_POINT);
    return world;
}

void unload(CityWorld& w) {
    if (w.terrain.id) { UnloadTexture(w.terrain); w.terrain.id = 0; }
}

// ---- Game-mode terrain + factory ----

Terrain genTerrain(uint32_t seed, int W, int H, int TS, bool bake) {
    (void)seed; // terrain shape is noise-based (deterministic), seed reserved for variants
    Terrain T; T.W = W; T.H = H; T.TS = TS; T.cx = W >> 1; T.cy = H >> 1;
    T.terr.assign(W * H, (uint8_t)Terr::Grass);
    double maxD = std::hypot((double)T.cx, (double)T.cy);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        Terr t = Terr::Grass;
        double lakeR = W * 0.1 + (vnoise(x * 0.3, y * 0.3, 2) - 0.5) * 3;
        bool lake = std::hypot(x - W * 0.12, y - H * 0.2) < lakeR;
        bool harbor = x > W * 0.84 && y > H * 0.72;
        if (lake || harbor) t = Terr::Water;
        else {
            double d = std::hypot((double)(x - T.cx), (double)(y - T.cy));
            if (d > maxD * 0.66 && vnoise(x * 0.3, y * 0.3, 5) > 0.5) t = Terr::Forest;
        }
        T.terr[y * W + x] = (uint8_t)t;
    }
    if (bake) {
        Image img = GenImageColor(W * TS, H * TS, BLACK);
        for (int py = 0; py < H * TS; ++py) for (int px = 0; px < W * TS; ++px) {
            int tx = px / TS, ty = py / TS;
            int cr, cg, cb; terrainColor((Terr)T.terr[ty * W + tx], px, py, cr, cg, cb);
            ImageDrawPixel(&img, px, py, Color{ (unsigned char)cr, (unsigned char)cg, (unsigned char)cb, 255 });
        }
        T.tex = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureFilter(T.tex, TEXTURE_FILTER_POINT);
    }
    return T;
}

void unloadTerrain(Terrain& t) {
    if (t.tex.id) { UnloadTexture(t.tex); t.tex.id = 0; }
}

bool isBuildable(const Terrain& t, int x, int y) {
    if (x < 0 || y < 0 || x >= t.W || y >= t.H) return false;
    Terr c = (Terr)t.terr[y * t.W + x];
    return c == Terr::Grass || c == Terr::Dirt;
}

} // namespace CityGen
