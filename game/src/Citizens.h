#pragma once

#include <vector>
#include <cstdint>
#include "raylib.h"
#include "Types.h"
#include "Economy.h"
#include "Buildings.h"

class World;

enum class JobState : uint8_t { Idle, GoToResource, Harvesting, GoToStore, Depositing };

struct Citizen {
    Vector2 pos{ 0, 0 };               // world pixels, smooth
    JobState state = JobState::Idle;
    int assignedBuilding = -1;         // index into buildings, -1 = unemployed
    ResourceType carrying = ResourceType::Wood;
    int carryAmount = 0;
    std::vector<TileCoord> path;       // consumed front-to-back
    int targetResTile = -1;            // flat index of the resource tile being worked
    float timer = 0.0f;                // harvest timer
};

// Spawn START_CITIZENS at the town origin, Idle/unemployed.
void seedCitizens(std::vector<Citizen>& citizens, const World& world);

// Each tick: idle unemployed citizens claim an open slot of the nearest harvester.
void assignJobs(std::vector<Citizen>& citizens, std::vector<Building>& buildings);

// Advance one citizen's FSM by dt.
void updateCitizen(Citizen& c, World& world, std::vector<Building>& buildings,
                   Economy& econ, float dt);
