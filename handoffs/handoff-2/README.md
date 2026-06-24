# Handoff — Phase 3 : Ville vivante (croissance auto + rendu à paliers)

## Overview
Two systems that make the city feel alive and reward progression:
1. **Auto-construction** — the player sets intent; the city builds itself. A road network grows
   in rings from the center, parcels are auto-zoned (downtown / residential / industrial /
   agricultural), and each parcel has a *birth time* tied to its distance — so the city fills
   outward on its own, with the **skyline rising last**.
2. **Tiered rendering** — the **render engine levels up each era**. Age I keeps the current flat
   pixel look; Age IV reaches a cinematic dusk skyline. Same world, same geometry — only the
   render features change. Visual fidelity becomes a progression reward.

## About the design files
`Phase 3 — Ville Vivante.dc.html` is an **interactive design reference rendered in
`<canvas>` + JavaScript** (open in a browser; it loads `support.js` from the same folder).
It is **not production code to ship** — it's the spec for the look and behavior. The target is
**C++20 / raylib**. Reproduce the growth model and the tier features below in the engine.

> ⚠️ This reference is canvas-driven. DOM-screenshot tools render it blank — view it live in a
> browser, not via html-to-image capture.

## Fidelity
**High-fidelity for the systems and the render tiers.** The exact thresholds, frequencies, and
feature gates below are the spec. Geometry (positions, heights) is identical across all 4 tiers;
only rendering passes differ.

---

## 1. Growth model

All deterministic from a seed. Grid `W×H`, tile size `TS`, center `(cx,cy)`, `maxD = hypot(cx,cy)`.
A global timeline `t ∈ [0,1]` drives everything; each element has a `tBorn` and appears when
`t ≥ tBorn`, with a short pop-in.

### Roads (grow in rings)
- Pick **avenue lines** outward from center with *irregular* spacing: from `cx`, step by
  `3 + rand(0..3)` in both directions to get a set of column x's; same for row y's from `cy`.
  (Irregular spacing avoids a rigid grid.)
- A tile is **road** if it lies on an avenue column/row, is buildable (land), and its Chebyshev
  distance from center `< maxD * 0.82` (outskirts stay road-free → fields/forest).
- `tBorn_road = (euclidDist / maxD) * 0.78 + rand*0.04` → roads expand outward over the first
  ~78% of the timeline. Main axes (`x==cx || y==cy`) are **avenues** (draw a center line).

### Zoning (auto-specialization)
```
d = dist(tile, center);  ang = atan2(dy, dx);  D = d / maxD
if D < 0.16:                         downtown   (core, towers, finance)
elif D > 0.62:                       agricultural (fields + barns, outer ring)
elif ang ∈ (-0.5, 0.8) and D < 0.58: industrial   (one contiguous wedge, east-south)
else:                                residential
```

### Parcels (buildings fill in)
- Iterate buildable, non-road tiles **sorted by distance from center ascending** (inner fills
  first). A tile becomes a building if it's adjacent to a road and the chosen footprint fits
  (all tiles buildable, not road, not occupied). Fallback to 1×1.
- `tBorn_build = (d/maxD)*0.74 + 0.03 + rand*0.05` (just after its road). District overrides:
  - **downtown → `0.72 + rand*0.25`** (towers rise in the final age = the payoff)
  - **industrial → `max(tBorn, 0.42 + rand*0.18)`**
- **Agricultural**: most tiles become **fields** (crop rows); occasional **barns** near roads.
- **Trees** scatter on free residential/downtown tiles (`rand < 0.05`).

### Eras (from `t`)
`t<0.25` → I Campement · `<0.5` → II Village · `<0.75` → III Ville · else IV Métropole.
HUD counters derive from revealed builds: `pop = Σ cap` (residential 5, downtown 24, others 0);
`coins ≈ t²·7200 + downtownCount·240 + pop·6`.

### Pop-in
`k = easeOut( (t - tBorn) / 0.05 )` clamped 0..1. Buildings rise (extrusion scales by `k`),
trees scale by `k`.

---

## 2. Tiered rendering (the glow-up)

Live demo maps **`tier = 1 + 3·t`** (Age I→IV ⇒ tier 1→4). Features ramp continuously; the
comparison frames use integer tiers 1/2/3/4 on the **same** world. Draw order: terrain →
fields → roads → **tall objects (buildings+trees) sorted by base-Y ascending** (correct 2.5D
occlusion) → ambiance overlays.

### Building extrusion (the core "not-a-flat-square" trick)
```
em   = max(0, (tier-1)/3)          // 0 at Age I (flat) → 1 at Age IV
extr = height * em * k             // px of vertical rise (k = pop-in)
```
Heights (full, at tier 4): residential **13–26**, industrial **16–26**, downtown **34–86**
(footprint-scaled towers), barn **12**.

Render per building at footprint pixel rect `(px,py,w,hT)`:
1. **Shadow** (tier ≥ 1.6): offset `(2 + em*9)` down-right, `rgba(0,0,0, 0.1 + em*0.13)`.
2. **South wall** (when `extr > 2`): rect `(px, py+hT-extr, w, extr)` in wall color;
   bottom 42% darkened `rgba(0,0,0,0.18)` (ambient occlusion); 1px top rim `rgba(255,255,255,0.05)`.
3. **Windows** (tier ≥ 2.6 and `extr > 10`): grid step 5×6 px; a window is **lit** when
   `frac(sin(x*12.9 + y*4.7)*437) > (tier≥3.6 ? 0.32 : 0.55)`. Lit = `winCol`, else dark.
   **Bloom** (tier ≥ 3.5): draw a soft `winCol@0.35` rect behind each lit window.
4. **Roof**: footprint rect lifted up by `extr` → `(px, py-extr, w, hT)`, district roof color;
   ridge line `roof+22` at mid; 1px border `roof-30`. **Rim-light** (tier ≥ 3.4): warm 1px on
   top + left edges `rgba(255,224,170,0.16)`.
5. **Flat fallback** (tier < 1.5): `extr≈0` → just the roof rect + border + a few jitter pixels
   = the current Age-I flat look. *Preserve this exactly for Age I.*

### Props (gated by tier)
- `stack` (industrial, ≥1.8): dark chimney; **animated smoke** discs (≥2.2) drifting via `now`.
- `chimney` (residential, ≥1.8): small box + smoke puff (≥2.4).
- `antenna` (downtown, ≥2.6): pole + blinking red light, with glow (≥3.5).

### Roads / fields
- Road fill `#4d5158` (→ `#474b52` at tier≥3). Tier ≥ 2: seam shading + **avenue center line**
  `rgba(206,180,90,0.7)` along the avenue direction. Field: crop rows; extra rows at tier ≥ 3.

### Ambiance overlays (post-process)
- **tier < 1.8** — gray veil `rgba(124,128,132, 0.14·(1.8-tier)/0.8)` (reads flatter/older).
- **tier ≥ 2.8** — radial **vignette**, alpha `0.14 + (tier-2.8)*0.18`.
- **tier ≥ 3.3** — **dusk** vertical gradient: top `rgba(58,40,92,·)` → mid magenta → bottom
  `rgba(255,168,84,·)`, strength `(tier-3.3)/0.7`. Combined with lit windows + bloom = the
  cinematic Age-IV look.

### Palettes (district)
- Residential roofs: terracotta `[176,87,60]`, blue `[79,111,156]`, brown `[150,100,72]`,
  slate `[112,122,136]`, sage `[126,144,98]`, tan `[156,120,80]` (±9 jitter). Wall `[104,108,116]`,
  windows `[234,202,124]`.
- Industrial: roofs `[100,104,112]`/`[122,92,78]`/`[108,110,116]`. Wall `[82,86,92]`. Prop `stack`.
- Downtown: finance roof `[196,168,86]` (gold) or glass `[74,100,128]`; wall `[66,60,48]`/`[54,66,84]`;
  windows `[244,214,130]` (gold). Prop `antenna`.
- Barn: roof `[150,62,50]`, wall `[120,96,70]`.
- Terrain (Nordique froid): water `[34,70,116]`, grass `[82,126,98]`, dirt `[104,98,88]`,
  forest canopy `[40,88,74]`.

---

## 3. raylib integration notes
- **One baked atlas** as before; buildings drawn as **two quads** — a roof quad (footprint) and
  a south-wall quad (height `extr`) — plus a shadow quad. Sort draws by base-Y for occlusion.
- **Tier features = post-process passes gated by current era.** Implement as a stack you enable
  progressively: directional shadow offset → wall AO → emissive window pass → bloom (downsample +
  threshold + blur, gated tier≥3.5) → dusk color-grade gradient → vignette. Drive their
  strength by `tier = 1 + 3·ageProgress` for a smooth ramp, or step per era.
- Window emissive + bloom is the single highest-impact upgrade; do it with a shader on an
  emissive mask (lit-window texels) rather than per-pixel CPU.
- Keep Age I = flat atlas quads, **no** post passes → identical to Phase 1, cheap.
- Smoke/antenna blink are time-driven (`GetTime()`), independent of the build timeline.

## Files in this bundle
- `Phase 3 — Ville Vivante.dc.html` — interactive reference (open in a browser).
- `support.js` — runtime the reference needs (same folder).

## What to build
Add the growth simulation (road rings + zoning + birth-time reveal) and the tiered renderer
(extrusion + shadows + lit windows + dusk/bloom ambiance, gated by the era reached) on top of the
Phase 1/2 codebase. The world is generated once; the render tier is a function of the current age.
