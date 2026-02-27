#pragma once
#include "ECS.h"
#include "Components.h"
#include "ActorComponent.h"
#include <SDL3/SDL.h>

// ============================================================================
// PlayerController — Uses ActorComponent.moveX/moveY instead of raw velocity
// ============================================================================
// Velocity and gravity are tracked HERE (the actor itself has no concept of
// velocity — it only knows how to move 1px at a time). Each frame we compute
// how far we want to move and pass it to the actor.
// ============================================================================
struct PlayerController : public Component
{
    // Tuning constants — tweak these to taste
    float moveSpeed = 3.0f;
    float gravity = 1.0f;
    float jumpForce = -28.0f;
    float maxFallSpeed = 10.0f;

    // Tracked velocity (NOT on TransformComponent — the actor handles position)
    float velocityX = 0.0f;
    float velocityY = 0.0f;

    ActorComponent* actor = nullptr;
    bool grounded = false;

    void init() override
    {
        actor = &entity->getComponent<ActorComponent>();
    }

    void update() override
    {
        const bool* keys = SDL_GetKeyboardState(nullptr);

        // Only override X if player is pressing a movement key
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])
            velocityX = -moveSpeed;
        else if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT])
            velocityX = moveSpeed;
        else
            velocityX *= 0.9f;  // friction — knockback decays naturally

        // Gravity
        velocityY += gravity;
        if (velocityY > maxFallSpeed)
            velocityY = maxFallSpeed;

        // Jump
        if (grounded && (keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_UP]))
            velocityY = jumpForce;

        actor->moveX(velocityX, [this]() { velocityX = 0.0f; });
        actor->moveY(velocityY, [this]() { velocityY = 0.0f; });

        grounded = actor->isOnGround();
    }
};