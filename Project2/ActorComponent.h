#pragma once
#include "ECS.h"
#include "Components.h"
#include "ColliderComponent.h"
#include <cmath>
#include <functional>
#include <vector>

// Forward declaration
struct SolidBodyComponent;

// ============================================================================
// ActorComponent — Celeste/TowerFall style Actor
// ============================================================================
// Actors move one pixel at a time, accumulating fractional remainders.
// They NEVER overlap solids — collisions are prevented, not corrected.
// ============================================================================
struct ActorComponent : public Component
{
    // Remainder accumulators for sub-pixel movement
    float xRemainder = 0.0f;
    float yRemainder = 0.0f;

    // Callback type for collision responses
    using CollisionCallback = std::function<void()>;

    // Called by SolidBodyComponent — override to customize riding behavior
    // Default: riding if actor's bottom is flush with solid's top
    bool isRiding(Entity* solid);

    // Called when squeezed between two solids — default: destroy the actor
    void squish();

    // Core movement functions — these are what you call to move the actor.
    // amount: float (sub-pixel precision, remainder is accumulated)
    // onCollide: optional callback invoked if we hit a solid
    void moveX(float amount, CollisionCallback onCollide = nullptr);
    void moveY(float amount, CollisionCallback onCollide = nullptr);

    // Check if this actor's collider overlaps any solid at a given offset
    bool collidesWithSolidAt(int offsetX, int offsetY);

    // Check if grounded (solid directly below)
    bool isOnGround();

    void init() override {}
    void update() override {}
};