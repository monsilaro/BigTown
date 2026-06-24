#include "raylib.h"
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstring>

#include "Config.h"
#include "Types.h"
#include "Tiles.h"
#include "Economy.h"
#include "World.h"
#include "TextureGen.h"
#include "Buildings.h"
#include "Citizens.h"
#include "Camera.h"

static const char* kBuildNames[] = { "Storehouse", "Woodcutter", "Quarry" };

// HUD swatch colors (Nordique froid).
static const Color HUD_WOOD = { 116,  86,  72, 255 };
static const Color HUD_ROCK = { 112, 120, 134, 255 };
static const Color HUD_CIT  = { 240, 150,  40, 255 };
static const Color UI_GREEN = { 111, 169,  75, 255 };

static TileCoord cursorTile(const Camera2D& cam) {
    Vector2 wm = GetScreenToWorld2D(GetMousePosition(), cam);
    return { (int)std::floor(wm.x / TILE_SIZE), (int)std::floor(wm.y / TILE_SIZE) };
}

static void handleBuildInput(World& world, std::vector<Building>& buildings, Economy& econ,
                             const Camera2D& cam, int& selected) {
    if (IsKeyPressed(KEY_ONE))   selected = 0;
    if (IsKeyPressed(KEY_TWO))   selected = 1;
    if (IsKeyPressed(KEY_THREE)) selected = 2;
    if (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_ESCAPE)) selected = -1;

    if (selected < 0) return;
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) { selected = -1; return; }

    BuildingType type = (BuildingType)selected;
    TileCoord t = cursorTile(cam);
    int cw = 0, cs = 0; buildCost(type, cw, cs);
    bool valid = canPlace(world, type, t.x, t.y) && econ.canAfford(cw, cs);
    if (valid && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        placeBuilding(world, buildings, econ, type, t.x, t.y);
}

static void drawTerrain(const World& world, const Texture2D& atlas, const Camera2D& cam) {
    Vector2 tl = GetScreenToWorld2D({ 0, 0 }, cam);
    Vector2 br = GetScreenToWorld2D({ (float)SCREEN_W, (float)SCREEN_H }, cam);
    int x0 = std::max(0, (int)std::floor(tl.x / TILE_SIZE) - 1);
    int y0 = std::max(0, (int)std::floor(tl.y / TILE_SIZE) - 1);
    int x1 = std::min(MAP_W - 1, (int)std::floor(br.x / TILE_SIZE) + 1);
    int y1 = std::min(MAP_H - 1, (int)std::floor(br.y / TILE_SIZE) + 1);
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            DrawTextureRec(atlas, TextureGen::srcTerrain(world.getTile(x, y)),
                           { (float)(x * TILE_SIZE), (float)(y * TILE_SIZE) }, WHITE);
}

static void drawBuildings(const std::vector<Building>& buildings, const Texture2D& atlas) {
    for (const auto& b : buildings)
        DrawTextureRec(atlas, TextureGen::srcBuilding(b.type),
                       { (float)(b.tx * TILE_SIZE), (float)(b.ty * TILE_SIZE) }, WHITE);
}

static void drawCitizens(const std::vector<Citizen>& citizens, const Texture2D& atlas) {
    Rectangle src = TextureGen::srcCitizen();
    for (const auto& c : citizens)
        DrawTextureRec(atlas, src,
                       { c.pos.x - TextureGen::CIT_W * 0.5f, c.pos.y - TextureGen::CIT_H * 0.5f }, WHITE);
}

static void drawBuildGhost(const World& world, const Economy& econ, const Camera2D& cam, int selected) {
    if (selected < 0) return;
    BuildingType type = (BuildingType)selected;
    TileCoord t = cursorTile(cam);
    int cw = 0, cs = 0; buildCost(type, cw, cs);
    bool valid = canPlace(world, type, t.x, t.y) && econ.canAfford(cw, cs);
    Rectangle r = { (float)(t.x * TILE_SIZE), (float)(t.y * TILE_SIZE),
                    (float)(2 * TILE_SIZE), (float)(2 * TILE_SIZE) };
    Color c = valid ? GREEN : RED;
    DrawRectangleRec(r, Fade(c, 0.35f));
    DrawRectangleLinesEx(r, 2.0f, Fade(c, 0.9f));
}

static void drawHUD(const Economy& econ, int citizenCount, int selected) {
    // top bar
    DrawRectangle(0, 0, SCREEN_W, 34, { 14, 17, 20, 224 });
    DrawRectangle(0, 34, SCREEN_W, 1, { 44, 51, 59, 255 });

    // left cluster: WOOD / STONE / CITIZENS
    int x = 12;
    auto stat = [&](Color sw, const char* label, int val) {
        DrawRectangle(x, 10, 14, 14, sw);
        DrawRectangleLines(x, 10, 14, 14, { 0, 0, 0, 80 });
        const char* txt = TextFormat("%s %d", label, val);
        DrawText(txt, x + 20, 9, 16, RAYWHITE);
        x += 20 + MeasureText(txt, 16) + 26;
    };
    stat(HUD_WOOD, "WOOD", econ.wood);
    stat(HUD_ROCK, "STONE", econ.stone);
    stat(HUD_CIT,  "CITIZENS", citizenCount);

    // right cluster: BUILD label + selection pill
    const char* pill = (selected < 0) ? "Aucun"
                     : TextFormat("%s  [%d]", kBuildNames[selected], selected + 1);
    int pw = MeasureText(pill, 16) + 16;
    int px = SCREEN_W - 12 - pw;
    int bw = MeasureText("BUILD", 16);
    DrawText("BUILD", px - 10 - bw, 9, 16, { 195, 202, 209, 255 });
    DrawRectangle(px, 7, pw, 20, UI_GREEN);
    DrawText(pill, px + 8, 9, 16, { 14, 16, 19, 255 });

    // hotkey legend (bottom-left)
    DrawText("1 Storehouse   2 Woodcutter   3 Quarry   Esc/0 sortir",
             12, SCREEN_H - 44, 14, { 150, 160, 170, 255 });
}

// --shot helper: find a walkable 2x2 footprint near (cx,cy) not covering keepClear.
static bool findFootprint(const World& w, int cx, int cy, TileCoord keepClear, int& ox, int& oy) {
    for (int r = 1; r < 60; ++r)
        for (int dy = -r; dy <= r; ++dy)
            for (int dx = -r; dx <= r; ++dx) {
                int x = cx + dx, y = cy + dy;
                if (!canPlace(w, BuildingType::Storehouse, x, y)) continue;
                if (keepClear.x >= x && keepClear.x < x + 2 &&
                    keepClear.y >= y && keepClear.y < y + 2) continue;
                ox = x; oy = y; return true;
            }
    return false;
}

int main(int argc, char** argv) {
    bool shot = (argc > 1 && std::strcmp(argv[1], "--shot") == 0);

    InitWindow(SCREEN_W, SCREEN_H, "city-builder");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL); // Esc is used to exit build mode, not close the window

    World world; world.generate(WORLD_SEED);
    Texture2D atlas = TextureGen::bake();
    Economy econ;
    std::vector<Building> buildings;
    std::vector<Citizen> citizens; seedCitizens(citizens, world);
    Camera2D cam = makeCamera();
    int selected = -1; // build selection, -1 = none

    if (shot) {
        // Auto-place a storehouse + woodcutter near spawn so the screenshot shows
        // the harvest loop in action, and frame the camera on the action.
        TileCoord sp = world.spawnPoint();
        int sx, sy, wx, wy;
        if (findFootprint(world, sp.x - 3, sp.y - 3, sp, sx, sy))
            placeBuilding(world, buildings, econ, BuildingType::Storehouse, sx, sy);
        if (findFootprint(world, sp.x + 4, sp.y, sp, wx, wy))
            placeBuilding(world, buildings, econ, BuildingType::Woodcutter, wx, wy);
        cam.target = worldCenterOf(sp);
        cam.zoom = 2.2f;
        selected = 1; // show a build pill in the HUD
    }

    int frame = 0;
    while (!WindowShouldClose()) {
        float dt = shot ? (1.0f / 60.0f) : GetFrameTime(); // deterministic in shot mode
        if (!shot) updateCamera(cam, dt);
        if (!shot) handleBuildInput(world, buildings, econ, cam, selected);
        assignJobs(citizens, buildings);
        for (auto& c : citizens) updateCitizen(c, world, buildings, econ, dt);

        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode2D(cam);
            drawTerrain(world, atlas, cam);
            drawBuildings(buildings, atlas);
            drawBuildGhost(world, econ, cam, selected);
            drawCitizens(citizens, atlas);
        EndMode2D();
        drawHUD(econ, (int)citizens.size(), selected);
        DrawFPS(8, SCREEN_H - 24);
        EndDrawing();

        if (shot) {
            if (++frame == 9 * 60) TakeScreenshot("shot.png"); // ~9s in: citizens mid-loop
            if (frame >= 9 * 60 + 1) break;
        }
    }

    UnloadTexture(atlas);
    CloseWindow();
    return 0;
}
