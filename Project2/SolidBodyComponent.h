#pragma once
#include "ECS.h"
#include "Components.h"
#include "ColliderComponent.h"
#include <cmath>
#include <vector>

// Forward declaration
struct ActorComponent;

// ============================================================================
// SolidBodyComponent — Celeste/TowerFall style Solid
// ============================================================================
// Solids are level geometry. They can move, and when they do they either
// PUSH actors (if the movement causes overlap) or CARRY actors (if the
// actor is riding the solid). Push takes priority over carry.
//
// Solids never collide with other solids — they are guaranteed to reach
// their destination.
// ============================================================================
struct SolidBodyComponent : public Component
{
    float xRemainder = 0.0f;
    float yRemainder = 0.0f;

    // Whether actors can collide with this solid.
    // Temporarily set to false while the solid is pushing/carrying actors
    // so that the actors' MoveX/MoveY don't get stuck on *this* solid.
    bool collidable = true;

    // Move the solid by (x, y) — handles pushing and carrying all actors
    void move(float x, float y);

    void init() override {}
    void update() override {}
};