#include "Game.h"
#include "GameConfig.h"
#include <cstdio>
#include <algorithm>

using CityGen::Tall;
using CityGen::Spec;

// ---- tool / zone helpers ----
int Game::costOf(Tool t) {
    switch (t) {
        case Tool::ZoneR:    return GC::COST_R;
        case Tool::ZoneC:    return GC::COST_C;
        case Tool::ZoneI:    return GC::COST_I;
        case Tool::Bulldoze: return GC::COST_BULLDOZE;
        default:             return 0;
    }
}
static const char* districtOf(Cell z) {
    if (z == Cell::ZoneC) return "downtown";
    if (z == Cell::ZoneI) return "indus";
    return "resid";
}
static void zoneEcon(Cell z, int& popAdd, int& income) {
    if (z == Cell::ZoneR) { popAdd = GC::R_POP; income = GC::R_INC; }
    else if (z == Cell::ZoneC) { popAdd = GC::C_POP; income = GC::C_INC; }
    else { popAdd = GC::I_POP; income = GC::I_INC; } // ZoneI
}
static Cell zoneOfTool(Tool t) {
    switch (t) {
        case Tool::ZoneR: return Cell::ZoneR;
        case Tool::ZoneC: return Cell::ZoneC;
        case Tool::ZoneI: return Cell::ZoneI;
        default:          return Cell::Empty;
    }
}

void Game::init(CityGen::Terrain&& t) {
    terr = std::move(t);
    int n = terr.W * terr.H;
    cell.assign(n, Cell::Empty);
    bidx.assign(n, -1);
    growTimer.assign(n, 0.0f);
    buildings.clear();
    binfo.clear();
    coins = GC::START_COINS;
    population = 0; income = 0; era = 0; won = false; tickAcc = 0;
}

void Game::blockBounds(int bx, int by, int& x0, int& y0, int& x1, int& y1) const {
    x0 = bx * GC::BLK_STRIDE; y0 = by * GC::BLK_STRIDE;
    x1 = x0 + GC::BLK - 1;    y1 = y0 + GC::BLK - 1;
    if (x1 >= terr.W) x1 = terr.W - 1;
    if (y1 >= terr.H) y1 = terr.H - 1;
}

int Game::blockBuildable(int bx, int by) const {
    int x0, y0, x1, y1; blockBounds(bx, by, x0, y0, x1, y1);
    int n = 0;
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            if (CityGen::isBuildable(terr, x, y)) ++n;
    return n;
}

bool Game::blockHasContent(int bx, int by) const {
    int x0, y0, x1, y1; blockBounds(bx, by, x0, y0, x1, y1);
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            Cell c = cell[idx(x, y)];
            if (c == Cell::ZoneR || c == Cell::ZoneC || c == Cell::ZoneI || c == Cell::Building) return true;
        }
    return false;
}

void Game::clearTile(int x, int y) {
    int i = idx(x, y);
    if (cell[i] == Cell::Building) removeBuildingAt(x, y); // also clears footprint
    else { cell[i] = Cell::Empty; growTimer[i] = 0; }
}

bool Game::fitZone(int x, int y, int fw, int fh, Cell zone) const {
    for (int dy = 0; dy < fh; ++dy)
        for (int dx = 0; dx < fw; ++dx) {
            int xx = x + dx, yy = y + dy;
            if (!CityGen::isBuildable(terr, xx, yy)) return false;
            if (cell[idx(xx, yy)] != zone) return false; // same undeveloped zone only
        }
    return true;
}

// Lay a gutter road cell if the terrain allows and nothing built sits there.
void Game::layGutter(int x, int y) {
    if (!CityGen::isBuildable(terr, x, y)) return;
    int i = idx(x, y);
    if (cell[i] == Cell::Building) return;     // don't pave over a building
    if (cell[i] == Cell::Empty || cell[i] == Cell::Road) cell[i] = Cell::Road;
}

bool Game::applyBlock(Tool tool, int bx, int by, const char** msg) {
    if (msg) *msg = nullptr;
    if (bx < 0 || by < 0 || bx >= blocksX() || by >= blocksY()) return false;
    int x0, y0, x1, y1; blockBounds(bx, by, x0, y0, x1, y1);
    int cost = costOf(tool);

    if (tool == Tool::Bulldoze) {
        if (!blockHasContent(bx, by)) return false;        // nothing to clear
        if (coins < cost) { if (msg) *msg = "Fonds insuffisants"; return false; }
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                if (cell[idx(x, y)] != Cell::Road) clearTile(x, y);
        coins -= cost;
        return true;
    }

    // zoning a lot
    Cell z = zoneOfTool(tool);
    if (blockBuildable(bx, by) == 0) { if (msg) *msg = "Lot non constructible"; return false; }
    if (coins < cost) { if (msg) *msg = "Fonds insuffisants"; return false; }

    // auto-lay the gutter roads around the lot (shared with neighbours)
    for (int x = x0 - 1; x <= x1 + 1; ++x) { layGutter(x, y0 - 1); layGutter(x, y1 + 1); }
    for (int y = y0 - 1; y <= y1 + 1; ++y) { layGutter(x0 - 1, y); layGutter(x1 + 1, y); }

    // fill the lot with the zone (re-zoning clears any prior buildings)
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            if (!CityGen::isBuildable(terr, x, y)) continue;
            int i = idx(x, y);
            if (cell[i] == Cell::Building) clearTile(x, y);
            cell[i] = z; growTimer[i] = 0;
        }
    coins -= cost;
    return true;
}

void Game::developTile(int x, int y) {
    Cell z = cell[idx(x, y)];
    Spec sp = CityGen::specFor(districtOf(z), rng);
    if (!fitZone(x, y, sp.fw, sp.fh, z)) { sp.fw = 1; sp.fh = 1; }

    int bi = (int)buildings.size();
    Tall b = CityGen::makeTall(x, y, sp, terr.TS, 0.0f);
    buildings.push_back(b);
    BInfo info; info.growT = 0.0f; info.alive = true;
    zoneEcon(z, info.popAdd, info.income);
    binfo.push_back(info);

    for (int dy = 0; dy < sp.fh; ++dy)
        for (int dx = 0; dx < sp.fw; ++dx) {
            int ii = idx(x + dx, y + dy);
            cell[ii] = Cell::Building;
            bidx[ii] = bi;
            growTimer[ii] = 0;
        }

    population += info.popAdd;
    income     += info.income;
    recomputeEra();
}

void Game::removeBuildingAt(int x, int y) {
    int bi = bidx[idx(x, y)];
    if (bi < 0 || bi >= (int)buildings.size() || !binfo[bi].alive) return;
    const Tall& b = buildings[bi];
    population -= binfo[bi].popAdd;
    income     -= binfo[bi].income;
    binfo[bi].alive = false;
    for (int dy = 0; dy < b.fh; ++dy)
        for (int dx = 0; dx < b.fw; ++dx) {
            int ii = idx(b.x + dx, b.y + dy);
            if (ii >= 0 && ii < (int)cell.size()) { cell[ii] = Cell::Empty; bidx[ii] = -1; growTimer[ii] = 0; }
        }
    recomputeEra();
}

void Game::recomputeEra() {
    int e = 0;
    if (population >= GC::ERA_POP[0]) e = 1;
    if (population >= GC::ERA_POP[1]) e = 2;
    if (population >= GC::ERA_POP[2]) e = 3;
    era = e;
    if (era >= 3) won = true;
}

void Game::update(float dt) {
    const int W = terr.W, H = terr.H;
    // development: zoned tiles mature into buildings (lots are road-bounded by design)
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            int i = idx(x, y);
            Cell c = cell[i];
            if (c != Cell::ZoneR && c != Cell::ZoneC && c != Cell::ZoneI) continue;
            growTimer[i] += dt;
            if (growTimer[i] >= GC::GROW_DELAY) developTile(x, y);
        }

    // pop-in animation timers
    for (auto& bi : binfo) if (bi.alive && bi.growT < GC::POPIN) bi.growT += dt;

    // income tick
    tickAcc += dt;
    while (tickAcc >= GC::TICK) { coins += income; tickAcc -= GC::TICK; }
}

// ---- save / load (single text slot) ----
bool Game::save(const char* path) const {
    FILE* f = fopen(path, "wb");
    if (!f) return false;
    fprintf(f, "bigtown1\n%ld %d %d %d\n%d %d\n",
            coins, era, population, income, terr.W, terr.H);
    // cell grid as digits
    for (int i = 0; i < terr.W * terr.H; ++i) fputc('0' + (int)cell[i], f);
    fputc('\n', f);
    // alive buildings
    int alive = 0; for (const auto& bi : binfo) if (bi.alive) ++alive;
    fprintf(f, "%d\n", alive);
    for (size_t k = 0; k < buildings.size(); ++k) {
        if (!binfo[k].alive) continue;
        const Tall& b = buildings[k];
        fprintf(f, "%d %d %d %d %.3f %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
                b.x, b.y, b.fw, b.fh, b.height, (int)b.prop, b.cap, b.win ? 1 : 0,
                b.roof[0], b.roof[1], b.roof[2], b.wall[0], b.wall[1], b.wall[2],
                b.winCol[0], b.winCol[1], b.winCol[2], binfo[k].popAdd, binfo[k].income);
    }
    fclose(f);
    return true;
}

bool Game::load(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    char magic[16] = { 0 };
    int w = 0, h = 0;
    if (fscanf(f, "%15s", magic) != 1) { fclose(f); return false; }
    if (fscanf(f, "%ld %d %d %d %d %d", &coins, &era, &population, &income, &w, &h) != 6) { fclose(f); return false; }
    if (w != terr.W || h != terr.H) { fclose(f); return false; }
    fgetc(f); // newline after the header line
    int n = terr.W * terr.H;
    cell.assign(n, Cell::Empty);
    bidx.assign(n, -1);
    growTimer.assign(n, 0.0f);
    for (int i = 0; i < n; ++i) {
        int ch = fgetc(f);
        if (ch == '\n' || ch == EOF) { ch = '0'; }
        int v = ch - '0'; if (v < 0 || v > 5) v = 0;
        cell[i] = (Cell)v;
    }
    int nb = 0;
    if (fscanf(f, "%d", &nb) != 1) { fclose(f); return false; }
    buildings.clear(); binfo.clear();
    for (int k = 0; k < nb; ++k) {
        Tall b{}; b.isTree = false; b.tBorn = 0;
        int prop = 0, win = 0, popAdd = 0, inc = 0;
        if (fscanf(f, "%d %d %d %d %f %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
                   &b.x, &b.y, &b.fw, &b.fh, &b.height, &prop, &b.cap, &win,
                   &b.roof[0], &b.roof[1], &b.roof[2], &b.wall[0], &b.wall[1], &b.wall[2],
                   &b.winCol[0], &b.winCol[1], &b.winCol[2], &popAdd, &inc) != 19) break;
        b.prop = (CityGen::Prop)prop; b.win = win != 0;
        b.baseY = (b.y + b.fh) * terr.TS;
        int bi = (int)buildings.size();
        buildings.push_back(b);
        BInfo info; info.popAdd = popAdd; info.income = inc; info.growT = GC::POPIN; info.alive = true;
        binfo.push_back(info);
        for (int dy = 0; dy < b.fh; ++dy)
            for (int dx = 0; dx < b.fw; ++dx) {
                int ii = idx(b.x + dx, b.y + dy);
                if (ii >= 0 && ii < n) { cell[ii] = Cell::Building; bidx[ii] = bi; }
            }
    }
    fclose(f);
    tickAcc = 0;
    return true;
}
