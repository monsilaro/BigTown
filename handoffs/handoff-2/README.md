# Handoff 2 — (awaiting drop)

This folder is the landing zone for the **next** `Claude Design` handoff. It's empty on purpose.

## How to deliver handoff 2

Drop the handoff's files into this folder, e.g.:

```
handoffs/handoff-2/
├── README.md     ← (overwrite this) art/UX direction for the new scope
├── SPEC.md       ← gameplay/architecture spec for what to build
├── *.dc.html     ← optional interactive visual reference
└── support.js    ← runtime, if a .dc.html reference is included
```

Then implementation continues in `game/` (extend `src/`, keep tuning in `Config.h`), and the
result is logged in a `STATUS.md` here — same flow as
[handoff 1](../handoff-1-art-direction/STATUS.md).

## Expected scope (from Phase-1 spec's "Phase 2 hooks")

Phase 1 was deliberately built to let these slot in. Source: `handoff-1-art-direction/SPEC.md`
§"Phase 2 hooks". The actual handoff 2 spec overrides this — treat it as the likely direction:

- **Isometric renderer** — swap ortho → iso (diamond tiles + row depth-sort). Phase 1 keeps
  tile↔screen math localized; expect the handoff to formalize it into one projection module.
- **Growth loop** — Farm → Food, Houses → capacity; citizens spawn when housed + fed.
- **Needs / happiness**, day-night cycle, **resource regrowth**.
- **Per-storehouse inventory** + nearest-store routing (the deposit step already picks a store).
- **SoA citizens** + a fixed-timestep sim tick for determinism as entity counts grow.

## Phase-1 seams handoff 2 can build on (already in `game/src/`)

| Need | Where it already lives |
|------|------------------------|
| Tile ↔ world-pixel math | `Types.h` (`worldCenterOf`, `tileAtWorld`) — central spot to add a projection swap |
| All tunables | `Config.h` |
| Resource amounts / depletion | `World` (`resAmount`, `harvestOne`) — regrowth hooks here |
| Building types + costs | `Buildings.h` (`BuildingType`, `buildCost`) — add Farm/House here |
| Citizen FSM | `Citizens.h/.cpp` (`JobState`) — add needs/housing states here |
| Deposit routing | `Citizens.cpp` `routeToStore` already picks nearest store → per-store inventory later |

Nothing above is built yet — these are the intended insertion points, not existing features.
