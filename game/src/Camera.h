#pragma once

#include "raylib.h"
#include "raymath.h"
#include "Config.h"

// Camera2D pan (WASD/arrows) + wheel zoom toward cursor, clamped to map bounds.
inline Camera2D makeCamera() {
    Camera2D cam{};
    cam.target = { MAP_W * TILE_SIZE * 0.5f, MAP_H * TILE_SIZE * 0.5f };
    cam.offset = { SCREEN_W * 0.5f, SCREEN_H * 0.5f };
    cam.rotation = 0.0f;
    cam.zoom = 1.0f;
    return cam;
}

inline void updateCamera(Camera2D& cam, float dt) {
    // pan (slower when zoomed in)
    float pan = PAN_SPEED * dt / cam.zoom;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    cam.target.y -= pan;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  cam.target.y += pan;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  cam.target.x -= pan;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) cam.target.x += pan;

    // zoom toward cursor
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        Vector2 worldBefore = GetScreenToWorld2D(GetMousePosition(), cam);
        cam.zoom += wheel * 0.15f * cam.zoom;
        if (cam.zoom < ZOOM_MIN) cam.zoom = ZOOM_MIN;
        if (cam.zoom > ZOOM_MAX) cam.zoom = ZOOM_MAX;
        Vector2 worldAfter = GetScreenToWorld2D(GetMousePosition(), cam);
        cam.target.x += worldBefore.x - worldAfter.x;
        cam.target.y += worldBefore.y - worldAfter.y;
    }

    // clamp target to map bounds
    float mapW = MAP_W * (float)TILE_SIZE, mapH = MAP_H * (float)TILE_SIZE;
    if (cam.target.x < 0) cam.target.x = 0;
    if (cam.target.y < 0) cam.target.y = 0;
    if (cam.target.x > mapW) cam.target.x = mapW;
    if (cam.target.y > mapH) cam.target.y = mapH;
}
