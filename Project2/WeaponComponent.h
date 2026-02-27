#pragma once
#include "ECS.h"
#include "Components.h"
#include "ActorComponent.h"
#include "PlayerController.h"
#include <SDL3/SDL.h>
#include <cmath>
extern float g_camX, g_camY;
struct WeaponComponent : public Component
{
    float knockbackForce = 22.0f;
    float shootCooldown = 0.3f;
    float cooldownTimer = 0.0f;
    float mouseScreenX, mouseScreenY;
    float mouseWorldX, mouseWorldY;
    float angle = 0.0f;  // add as member variable at top
    // Pointers, not references
    Entity* owner = nullptr;
    TransformComponent* transformOwner = nullptr;

    TransformComponent* transform = nullptr;
    PlayerController* controller = nullptr;
    SpriteComponent* sprite = nullptr;

    // No constructor needed — init() handles everything
    WeaponComponent(Entity* ownerEntity) : owner(ownerEntity) {}
    void init() override
    {
        transformOwner = &owner->getComponent<TransformComponent>();
        transform = &entity->getComponent<TransformComponent>();
        controller = &owner->getComponent<PlayerController>();  // owner, not entity
        sprite = &entity->getComponent<SpriteComponent>();
    }

    void update() override
    {
        transform->position.x = transformOwner->position.x + 25;
        transform->position.y = transformOwner->position.y + 45;

        if (cooldownTimer > 0)
            cooldownTimer -= 1.0f / 60.0f;

        SDL_MouseButtonFlags mouseState = SDL_GetMouseState(&mouseScreenX, &mouseScreenY);
        mouseWorldX = mouseScreenX + g_camX;
        mouseWorldY = mouseScreenY + g_camY;

        // Angle from gun to cursor (in degrees for SDL)
        float dx = mouseWorldX - transform->position.x;
        float dy = mouseWorldY - transform->position.y;
        angle = std::atan2(dy, dx) * (180.0f / 3.14159f);
        sprite->angle = angle;
        sprite->pivot = { 0, sprite->destRect.h / 2.0f };

        if ((mouseState & SDL_BUTTON_LMASK) && cooldownTimer <= 0)
        {
            shoot();
            cooldownTimer = shootCooldown;
        }
    }

    void shoot()
    {
        float centerX = transform->position.x + transform->width / 2.0f;
        float centerY = transform->position.y + transform->height / 2.0f;

        float dx = mouseWorldX - centerX;
        float dy = mouseWorldY - centerY;

        std::cout << "mouse: " << mouseWorldX << ", " << mouseWorldY << std::endl;
        std::cout << "center: " << centerX << ", " << centerY << std::endl;
        std::cout << "dx: " << dx << " dy: " << dy << std::endl;
        float length = std::sqrt(dx * dx + dy * dy);
        if (length > 0)
        {
            dx /= length;
            dy /= length;
        }
        std::cout << -dx * knockbackForce << std::endl;
        controller->velocityX = -dx * knockbackForce;
        controller->velocityY = -dy * knockbackForce;
    }

 
};