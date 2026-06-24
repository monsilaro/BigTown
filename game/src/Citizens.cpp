#include "Citizens.h"
#include "World.h"
#include "Pathfind.h"
#include "Config.h"
#include <cmath>
#include <limits>
#include <utility>

void seedCitizens(std::vector<Citizen>& citizens, const World& world) {
    citizens.clear();
    Vector2 origin = worldCenterOf(world.spawnPoint());
    for (int i = 0; i < START_CITIZENS; ++i) {
        Citizen c;
        // small spread so they don't perfectly overlap
        c.pos = { origin.x + (float)((i % 2) * 6 - 3),
                  origin.y + (float)((i / 2) * 6 - 3) };
        citizens.push_back(c);
    }
}

static TileType resTileType(ResourceType r) {
    return r == ResourceType::Wood ? TileType::Forest : TileType::StoneDeposit;
}

void assignJobs(std::vector<Citizen>& citizens, std::vector<Building>& buildings) {
    for (auto& c : citizens) {
        if (c.assignedBuilding != -1) continue;
        TileCoord ct = tileAtWorld(c.pos);
        int best = -1, bestDist = std::numeric_limits<int>::max();
        for (int i = 0; i < (int)buildings.size(); ++i) {
            Building& b = buildings[i];
            if (!isHarvester(b.type) || b.workers >= WORKER_SLOTS) continue;
            int d = manhattan(ct, buildingCenter(b));
            if (d < bestDist) { bestDist = d; best = i; }
        }
        if (best != -1) {
            c.assignedBuilding = best;
            buildings[best].workers += 1;
        }
    }
}

// Move pos along the path at CITIZEN_SPEED, consuming waypoints. Returns true when
// the path is fully consumed (arrived).
static bool walkPath(Citizen& c, float dt) {
    float budget = CITIZEN_SPEED * TILE_SIZE * dt; // pixels this frame
    while (!c.path.empty() && budget > 0.0f) {
        Vector2 t = worldCenterOf(c.path.front());
        float dx = t.x - c.pos.x, dy = t.y - c.pos.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist <= budget || dist < 0.001f) {
            c.pos = t;
            budget -= dist;
            c.path.erase(c.path.begin());
        } else {
            c.pos.x += dx / dist * budget;
            c.pos.y += dy / dist * budget;
            budget = 0.0f;
        }
    }
    return c.path.empty();
}

static int nearestStorehouse(const std::vector<Building>& buildings, TileCoord from) {
    int best = -1, bestDist = std::numeric_limits<int>::max();
    for (int i = 0; i < (int)buildings.size(); ++i) {
        if (buildings[i].type != BuildingType::Storehouse) continue;
        int d = manhattan(from, buildingCenter(buildings[i]));
        if (d < bestDist) { bestDist = d; best = i; }
    }
    return best;
}

// Try to route an idle citizen toward a resource. Returns true if a path was set.
static bool routeToResource(Citizen& c, World& world, std::vector<Building>& buildings) {
    if (c.assignedBuilding < 0 || c.assignedBuilding >= (int)buildings.size()) return false;
    Building& b = buildings[c.assignedBuilding];
    TileType rt = resTileType(b.harvests);
    bool reachable = false;
    TileCoord outRes{ -1, -1 };
    auto path = Pathfind::toNearestResource(world, tileAtWorld(c.pos), rt, reachable, outRes);
    if (!reachable) return false;
    c.path = std::move(path);
    c.targetResTile = tileIndex(outRes);
    c.carrying = b.harvests;
    c.state = JobState::GoToResource;
    return true;
}

// Try to route a carrying citizen toward a storehouse. Returns true if path set.
static bool routeToStore(Citizen& c, World& world, std::vector<Building>& buildings) {
    int si = nearestStorehouse(buildings, tileAtWorld(c.pos));
    if (si < 0) return false;
    Building& s = buildings[si];
    bool reachable = false;
    auto path = Pathfind::toAdjacentRect(world, tileAtWorld(c.pos), s.tx, s.ty, s.w, s.h, reachable);
    if (!reachable) return false;
    c.path = std::move(path);
    c.state = JobState::GoToStore;
    return true;
}

void updateCitizen(Citizen& c, World& world, std::vector<Building>& buildings,
                   Economy& econ, float dt) {
    switch (c.state) {
        case JobState::Idle: {
            if (c.carryAmount > 0) {
                routeToStore(c, world, buildings); // else wait (no reachable store yet)
            } else if (c.assignedBuilding != -1) {
                routeToResource(c, world, buildings); // else stay idle
            }
            break;
        }
        case JobState::GoToResource: {
            // resource may have been depleted by another citizen en route
            TileCoord r{ c.targetResTile % MAP_W, c.targetResTile / MAP_W };
            if (c.targetResTile < 0 || !isResourceTile(world.getTile(r.x, r.y)) ||
                world.resAmountAt(r.x, r.y) <= 0) {
                c.state = JobState::Idle;
                break;
            }
            if (walkPath(c, dt)) { c.state = JobState::Harvesting; c.timer = 0.0f; }
            break;
        }
        case JobState::Harvesting: {
            TileCoord r{ c.targetResTile % MAP_W, c.targetResTile / MAP_W };
            if (c.targetResTile < 0 || !isResourceTile(world.getTile(r.x, r.y))) {
                c.state = JobState::Idle; // tile gone -> deposit or re-target
                break;
            }
            c.timer += dt;
            if (c.timer >= HARVEST_TIME) {
                c.timer -= HARVEST_TIME;
                if (world.harvestOne(r.x, r.y) > 0) c.carryAmount += 1;
                bool depleted = !isResourceTile(world.getTile(r.x, r.y));
                if (depleted) { c.targetResTile = -1; c.state = JobState::Idle; }
                else if (c.carryAmount >= CARRY_CAPACITY) { c.state = JobState::Idle; }
                // else keep harvesting
            }
            break;
        }
        case JobState::GoToStore: {
            if (walkPath(c, dt)) c.state = JobState::Depositing;
            break;
        }
        case JobState::Depositing: {
            econ.add(c.carrying, c.carryAmount);
            c.carryAmount = 0;
            c.state = JobState::Idle;
            break;
        }
    }
}
