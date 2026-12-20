#pragma once

#include "raylib.h"
#include "raymath.h"
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

// Entity Types for polymorphic identification
enum class EntityType {
    NONE,
    PLAYER,
    PLATFORM,
    COLLECTABLE,
    VINE,
    ANCHOR_NODE,
    BARRIER,
    HAZARD
};

// Platform Behaviors
enum class PlatformType {
    SOLID,      // Collides from all 4 directions
    ONE_WAY,    // Can jump through from bottom, stand on top
    MOVING,     // Moves between waypoints, carries entities
    TREE_BARK   // Vertical clingable tree bark
};

// Player Kinetic States for Canopy Snap
enum class PlayerMovementState {
    AIRBORNE,       // Free ballistic flight / gravity fall
    BRACHIATING,    // Hanging & swinging on a physics vine
    TAIL_PIVOTING,  // Snapped to anchor node, whipping along orbital arc
    WALL_SLIDING,   // Clinging to vertical tree bark
    POUNCING        // High-velocity kinetic smash burst
};

// Direction facing
enum class Direction {
    LEFT,
    RIGHT
};

// Frame-rate independent exponential smoothing factor: use as a += (b - a) * ExpLerpFactor(rate, dt)
inline float ExpLerpFactor(float rate, float dt) {
    return 1.0f - std::exp(-rate * dt);
}

// Frame-rate independent multiplicative damping factor: use as v *= ExpDampFactor(rate, dt)
inline float ExpDampFactor(float rate, float dt) {
    return std::exp(-rate * dt);
}

// Compatibility wrapper across Raylib 5.x (int x, int y) and Raylib 6.x (Vector2 center)
inline void DrawGlowCircle(Vector2 center, float radius, Color inner, Color outer) {
#if RAYLIB_VERSION_MAJOR >= 6
    DrawCircleGradient(center, radius, inner, outer);
#else
    DrawCircleGradient(static_cast<int>(center.x), static_cast<int>(center.y), radius, inner, outer);
#endif
}
