#pragma once

#include <cstdint>
#include "Config.h"

enum class ResourceType : uint8_t { Wood, Stone };

// Phase 1 uses one global stockpile (not per-storehouse).
struct Economy {
    int wood  = START_WOOD;
    int stone = START_STONE;

    bool canAfford(int w, int s) const { return wood >= w && stone >= s; }
    void spend(int w, int s)           { wood -= w; stone -= s; }
    void add(ResourceType t, int n) {
        if (t == ResourceType::Wood) wood += n; else stone += n;
    }
};
