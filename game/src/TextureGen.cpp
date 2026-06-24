#include "TextureGen.h"
#include <cstdint>
#include <cmath>
#include <vector>

namespace TextureGen {

// ---- Nordique froid palette (README §namespace Pal / reference themes) ----
namespace P {
    static const int water[3]    = {  34,  70, 116 };
    static const int grass[3]    = {  82, 126,  98 };
    static const int dirt[3]     = { 104,  98,  88 };
    static const int canopy[3]   = {  40,  88,  74 };
    static const int trunk[3]    = {  70,  60,  54 };
    static const int rock[3]     = { 112, 120, 134 };
    static const int rockEdge[3] = {  78,  86, 100 };
    static const int store[3]    = {  98,  92,  84 };
    static const int wood[3]     = { 116,  86,  72 };
    static const int quarry[3]   = { 106, 114, 126 };
    static const int citizen[3]  = { 240, 150,  40 };
}

// ---- value noise, ported 1:1 from the reference (Math.imul 32-bit hash) ----
static uint32_t hashu(int x, int y, int s) {
    int64_t hh = (int64_t)x * 374761393LL + (int64_t)y * 668265263LL + (int64_t)s * 1442695040LL;
    uint32_t h = (uint32_t)((uint64_t)hh & 0xFFFFFFFFull);
    h = (h ^ (h >> 13)) * 1274126177u;
    h = h ^ (h >> 16);
    return h;
}
static float fhash(int x, int y, int s) {
    return (float)((double)hashu(x, y, s) / 4294967295.0);
}
static float vnoise(double x, double y, int s) {
    double xi = std::floor(x), yi = std::floor(y);
    double xf = x - xi, yf = y - yi;
    double u = xf * xf * (3 - 2 * xf), v = yf * yf * (3 - 2 * yf);
    int ix = (int)xi, iy = (int)yi;
    double a = fhash(ix, iy, s),     b = fhash(ix + 1, iy, s);
    double c = fhash(ix, iy + 1, s), d = fhash(ix + 1, iy + 1, s);
    return (float)(a * (1 - u) * (1 - v) + b * u * (1 - v) + c * (1 - u) * v + d * u * v);
}
static int cl(double v) { return v < 0 ? 0 : v > 255 ? 255 : (int)v; }

// ---- per-pixel terrain recipe (reference terrainColor) ----
struct RGB { int r, g, b; };

static RGB baseJitter(int gx, int gy, const int base[3], double amp) {
    double n = vnoise(gx * 0.13, gy * 0.13, 11);
    double j = (n - 0.5) * 2 * amp;
    double r = base[0] + j, g = base[1] + j, b = base[2] + j;
    double sp = vnoise(gx * 0.85, gy * 0.85, 7);
    if (sp < 0.07) { r -= 22; g -= 22; b -= 12; }
    else if (sp > 0.94) { r += 12; g += 16; b += 8; }
    return { (int)r, (int)g, (int)b };
}

static RGB terrainColor(TileType type, int gx, int gy) {
    int lx = ((gx % 24) + 24) % 24, ly = ((gy % 24) + 24) % 24;
    int tx = (int)std::floor(gx / 24.0), ty = (int)std::floor(gy / 24.0);
    double r = 0, g = 0, b = 0;

    if (type == TileType::Water) {
        r = P::water[0]; g = P::water[1]; b = P::water[2];
        double n = vnoise(gx * 0.15, gy * 0.15, 11);
        double j = (n - 0.5) * 2 * 10; r += j; g += j; b += j;
        double rip = vnoise(gx * 0.22, gy * 0.16, 5);
        if (rip > 0.72) { r += 22; g += 30; b += 34; }
        return { cl(r), cl(g), cl(b) };
    }
    if (type == TileType::Dirt) { RGB c = baseJitter(gx, gy, P::dirt, 14); return { cl(c.r), cl(c.g), cl(c.b) }; }
    if (type == TileType::Grass) { RGB c = baseJitter(gx, gy, P::grass, 14); return { cl(c.r), cl(c.g), cl(c.b) }; }
    if (type == TileType::Forest) {
        RGB c = baseJitter(gx, gy, P::grass, 14); r = c.r; g = c.g; b = c.b;
        double cx = 12 + (fhash(tx, ty, 3) - 0.5) * 3;
        double cy = 11 + (fhash(tx, ty, 4) - 0.5) * 3;
        double edge = (vnoise(gx * 0.5, gy * 0.5, 3) - 0.5) * 3;
        double dist = std::hypot(lx - cx, ly - cy);
        double rad = 8 + edge;
        if (dist < rad) {
            double cn = vnoise(gx * 0.3, gy * 0.3, 9);
            double cj = (cn - 0.5) * 2 * 12;
            r = P::canopy[0] + cj; g = P::canopy[1] + cj; b = P::canopy[2] + cj;
            if (dist > rad - 2) { r -= 16; g -= 18; b -= 16; }
            else if (cn > 0.7) { r += 12; g += 20; b += 10; }
        }
        if (lx >= 11 && lx <= 12 && ly >= (int)std::floor(cy) + 5 && ly <= (int)std::floor(cy) + 9) {
            r = P::trunk[0]; g = P::trunk[1]; b = P::trunk[2];
        }
        return { cl(r), cl(g), cl(b) };
    }
    if (type == TileType::StoneDeposit) {
        RGB c = baseJitter(gx, gy, P::grass, 14); r = c.r; g = c.g; b = c.b;
        double cx = 12 + (fhash(tx, ty, 13) - 0.5) * 2;
        double cy = 12 + (fhash(tx, ty, 14) - 0.5) * 2;
        double edge = (vnoise(gx * 0.6, gy * 0.6, 15) - 0.5) * 4;
        double dist = std::hypot(lx - cx, ly - cy);
        double rad = 7 + edge;
        if (dist < rad) {
            double rn = vnoise(gx * 0.4, gy * 0.4, 17);
            double rj = (rn - 0.5) * 2 * 14;
            r = P::rock[0] + rj; g = P::rock[1] + rj; b = P::rock[2] + rj;
            if (dist > rad - 2) { r = P::rockEdge[0]; g = P::rockEdge[1]; b = P::rockEdge[2]; }
            else if (rn > 0.75) { r += 22; g += 22; b += 24; }
        }
        return { cl(r), cl(g), cl(b) };
    }
    return { P::grass[0], P::grass[1], P::grass[2] };
}

// ---- small CPU cell with straight-alpha source-over (matches <canvas>) ----
struct Cell {
    int w, h;
    std::vector<float> r, g, b, a; // straight alpha, 0..255 colors, 0..1 alpha
    Cell(int W, int H) : w(W), h(H), r(W*H,0), g(W*H,0), b(W*H,0), a(W*H,0) {}
    void over(int x, int y, double sr, double sg, double sb, double sa) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        int i = y * w + x;
        double da = a[i];
        double oa = sa + da * (1 - sa);
        if (oa <= 0) { r[i]=g[i]=b[i]=a[i]=0; return; }
        r[i] = (float)((sr * sa + r[i] * da * (1 - sa)) / oa);
        g[i] = (float)((sg * sa + g[i] * da * (1 - sa)) / oa);
        b[i] = (float)((sb * sa + b[i] * da * (1 - sa)) / oa);
        a[i] = (float)oa;
    }
    void set(int x, int y, double sr, double sg, double sb) { over(x, y, sr, sg, sb, 1.0); }
    void fill(int x0, int y0, int ww, int hh, double sr, double sg, double sb, double sa = 1.0) {
        for (int y = y0; y < y0 + hh; ++y)
            for (int x = x0; x < x0 + ww; ++x) over(x, y, sr, sg, sb, sa);
    }
    void blitTo(Image* img, int ox, int oy) const {
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            int i = y * w + x;
            Color c = { (unsigned char)cl(r[i]), (unsigned char)cl(g[i]),
                        (unsigned char)cl(b[i]), (unsigned char)cl(a[i] * 255.0) };
            ImageDrawPixel(img, ox + x, oy + y, c);
        }
    }
};

// Canonical world offsets per terrain type (identical to the reference swatches).
static void terrainCell(Cell& c, TileType t, int gx0, int gy0) {
    for (int y = 0; y < TERR_CELL; ++y)
        for (int x = 0; x < TERR_CELL; ++x) {
            RGB col = terrainColor(t, gx0 + x, gy0 + y);
            c.set(x, y, col.r, col.g, col.b);
        }
}

static void buildingCell(Cell& c, BuildingType type) {
    const int* base = type == BuildingType::Storehouse ? P::store
                    : type == BuildingType::Woodcutter ? P::wood : P::quarry;
    int ridge[3]  = { base[0] + 42, base[1] + 36, base[2] + 30 };
    int border[3] = { base[0] - 34, base[1] - 26, base[2] - 18 };
    // ref keyed jitter on the type-string length: "storehouse"=10,"woodcutter"=10,"quarry"=6 (+5)
    int seed = (type == BuildingType::Quarry ? 6 : 10) + 5;

    // drop shadow
    for (int x = 8; x < 44; ++x) for (int y = 44; y < 47; ++y) c.over(x, y, 0, 0, 0, 0.30);
    // roof body
    for (int y = 5; y < 44; ++y) for (int x = 6; x < 43; ++x) {
        double n = vnoise(x * 0.35, y * 0.35, seed);
        double j = (n - 0.5) * 2 * 7;
        double pitch = y < 24 ? 10 : -9;
        c.set(x, y, base[0] + j + pitch, base[1] + j + pitch, base[2] + j + pitch);
    }
    // ridge
    for (int x = 6; x < 43; ++x) { c.set(x, 23, ridge[0], ridge[1], ridge[2]);
                                   c.set(x, 24, ridge[0]-12, ridge[1]-12, ridge[2]-12); }
    // border outline
    for (int x = 6; x < 43; ++x) { c.set(x, 5, border[0], border[1], border[2]);
                                   c.set(x, 42, border[0], border[1], border[2]); }
    for (int y = 5; y < 43; ++y) { c.set(6, y, border[0], border[1], border[2]);
                                   c.set(42, y, border[0], border[1], border[2]); }

    if (type == BuildingType::Storehouse) {
        for (int y = 33; y < 42; ++y) for (int x = 18; x < 31; ++x) c.set(x, y, 200, 170, 118);
        for (int y = 33; y < 42; ++y) { c.set(18, y, 120, 96, 60); c.set(30, y, 120, 96, 60); }
        for (int x = 18; x < 31; ++x) c.set(x, 33, 120, 96, 60);
        for (int y = 34; y < 41; ++y) c.set(24, y, 150, 124, 84);
    } else if (type == BuildingType::Woodcutter) {
        int mk[3] = { P::canopy[0] + 18, P::canopy[1] + 26, P::canopy[2] + 8 };
        for (int y = 7; y < 14; ++y) for (int x = 33; x < 41; ++x) c.set(x, y, mk[0], mk[1], mk[2]);
        for (int y = 7; y < 14; ++y) c.set(33, y, mk[0]-22, mk[1]-38, mk[2]-16);
        for (int x = 33; x < 41; ++x) { c.set(x, 7, mk[0]-22, mk[1]-38, mk[2]-16);
                                        c.set(x, 13, mk[0]-22, mk[1]-38, mk[2]-16); }
        for (int x = 14; x < 24; ++x) { c.set(x, 38, P::trunk[0]+46, P::trunk[1]+28, P::trunk[2]+10);
                                        c.set(x, 40, P::trunk[0]+60, P::trunk[1]+40, P::trunk[2]+18); }
    } else { // Quarry
        for (int y = 32; y < 42; ++y) for (int x = 28; x < 40; ++x) {
            double n = vnoise(x * 0.5, y * 0.5, 2);
            c.set(x, y, P::rock[0] + (n-0.5)*30, P::rock[1] + (n-0.5)*30, P::rock[2] + (n-0.5)*30);
        }
        for (int y = 32; y < 42; ++y) c.set(28, y, P::rockEdge[0], P::rockEdge[1], P::rockEdge[2]);
        for (int x = 28; x < 40; ++x) c.set(x, 32, P::rockEdge[0], P::rockEdge[1], P::rockEdge[2]);
    }
}

static void citizenCell(Cell& c) {
    const int* body = P::citizen;
    int out[3]  = { 28, 24, 30 };
    int skin[3] = { 240, 200, 150 };
    int legs[3] = { 48, 48, 64 };
    c.fill(4, 1, 6, 6, out[0], out[1], out[2]);     // head outline
    c.fill(3, 6, 8, 9, out[0], out[1], out[2]);     // torso outline
    c.fill(4, 14, 3, 4, out[0], out[1], out[2]);    // legs outline L
    c.fill(8, 14, 3, 4, out[0], out[1], out[2]);    // legs outline R
    c.fill(5, 2, 4, 4, skin[0], skin[1], skin[2]);  // head
    c.fill(4, 7, 6, 6, body[0], body[1], body[2]);  // torso
    c.fill(3, 8, 1, 4, body[0], body[1], body[2]);  // arm L
    c.fill(10, 8, 1, 4, body[0], body[1], body[2]); // arm R
    c.fill(5, 14, 2, 3, legs[0], legs[1], legs[2]); // leg L
    c.fill(8, 14, 2, 3, legs[0], legs[1], legs[2]); // leg R
    c.fill(7, 7, 3, 6, 0, 0, 0, 0.18);              // right-side shade
}

Texture2D bake() {
    Image img = GenImageColor(ATLAS_W, ATLAS_H, BLANK);

    // terrain cells at the reference's canonical world offsets
    struct { TileType t; int gx, gy; } terr[] = {
        { TileType::Water,        120, 48 },
        { TileType::Grass,        216, 24 },
        { TileType::Dirt,         312, 120 },
        { TileType::Forest,       0,   0 },
        { TileType::StoneDeposit, 48,  96 },
    };
    for (auto& e : terr) {
        Cell c(TERR_CELL, TERR_CELL);
        terrainCell(c, e.t, e.gx, e.gy);
        c.blitTo(&img, (int)e.t * TERR_CELL, 0);
    }
    for (int i = 0; i < (int)BuildingType::Count; ++i) {
        Cell c(BLD_CELL, BLD_CELL);
        buildingCell(c, (BuildingType)i);
        c.blitTo(&img, i * BLD_CELL, BLD_Y);
    }
    {
        Cell c(CIT_W, CIT_H);
        citizenCell(c);
        c.blitTo(&img, 0, CIT_Y);
    }

    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_POINT); // nearest-neighbor, crisp pixels
    return tex;
}

} // namespace TextureGen
