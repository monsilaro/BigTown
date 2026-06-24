#pragma once

// Phase 3 growth timeline. t in [0,1] drives both the build reveal and the render
// tier (tier = 1 + 3t). Full playthrough = 18 s (reference DUR).
struct Timeline {
    float t = 0.0f;
    bool  playing = true;
    static constexpr float DUR = 18.0f;

    void advance(float dt) {
        if (playing) { t += dt / DUR; if (t >= 1.0f) { t = 1.0f; playing = false; } }
    }
    void toggle() { if (t >= 1.0f && !playing) t = 0.0f; playing = !playing; }
    void replay() { t = 0.0f; playing = true; }
    void scrub(float d) { t += d; if (t < 0) t = 0; if (t > 1) t = 1; playing = false; }
    void setT(float v) { t = v < 0 ? 0 : v > 1 ? 1 : v; playing = false; }

    float tier() const { return 1.0f + 3.0f * t; }
    int   era()  const { return t < 0.25f ? 0 : t < 0.5f ? 1 : t < 0.75f ? 2 : 3; }
};
