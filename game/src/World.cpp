#include "World.h"
#include "Config.h"
#include "FastNoiseLite.h"
#include <algorithm>

void World::generate(int seed) {
    const int N = MAP_W * MAP_H;
    tiles.assign(N, (uint8_t)TileType::Grass);
    resAmount.assign(N, 0);
    occupied.assign(N, 0);

    FastNoiseLite elev;   elev.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    elev.SetSeed(seed);   elev.SetFrequency(ELEV_FREQ);
    FastNoiseLite forest; forest.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    forest.SetSeed(seed + 1); forest.SetFrequency(FOREST_FREQ);
    FastNoiseLite stone;  stone.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    stone.SetSeed(seed + 2);  stone.SetFrequency(STONE_FREQ);

    for (int y = 0; y < MAP_H; ++y) {
        for (int x = 0; x < MAP_W; ++x) {
            int i = tileIndex(x, y);
            float e = elev.GetNoise((float)x, (float)y);
            if (e < WATER_LEVEL) {
                tiles[i] = (uint8_t)TileType::Water;
                continue;
            }
            tiles[i] = (uint8_t)TileType::Grass;
            if (forest.GetNoise((float)x, (float)y) > FOREST_THRESH) {
                tiles[i] = (uint8_t)TileType::Forest;
                resAmount[i] = FOREST_WOOD;
            } else if (stone.GetNoise((float)x, (float)y) > STONE_THRESH) {
                tiles[i] = (uint8_t)TileType::StoneDeposit;
                resAmount[i] = STONE_AMOUNT;
            }
        }
    }

    // Spawn: nearest walkable Grass tile to map center, by spiral scan.
    const int cx = MAP_W / 2, cy = MAP_H / 2;
    spawn = { cx, cy };
    for (int r = 0; r < std::max(MAP_W, MAP_H); ++r) {
        bool found = false;
        for (int dy = -r; dy <= r && !found; ++dy) {
            for (int dx = -r; dx <= r && !found; ++dx) {
                if (std::max(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy) != r) continue; // ring only
                int x = cx + dx, y = cy + dy;
                if (inBounds(x, y) && getTile(x, y) == TileType::Grass) {
                    spawn = { x, y };
                    found = true;
                }
            }
        }
        if (found) break;
    }
}

int World::harvestOne(int x, int y) {
    int i = tileIndex(x, y);
    TileType t = static_cast<TileType>(tiles[i]);
    if (!isResourceTile(t) || resAmount[i] <= 0) return 0;
    resAmount[i] -= 1;
    if (resAmount[i] <= 0) {
        tiles[i] = (uint8_t)(t == TileType::Forest ? TileType::Grass : TileType::Dirt);
        resAmount[i] = 0;
    }
    return 1;
}
