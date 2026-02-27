#pragma once

#include "Game.hpp"
#include "ECS.h"
#include "Components.h"

class KeyboardController : public Component
{
public:
    TransformComponent* positionComponent;

	void init() override
	{
		positionComponent = &entity->getComponent<TransformComponent>();
	}

    void update() override
    {
        const bool* keystates = SDL_GetKeyboardState(NULL);

        // reset horizontal only
        positionComponent->velocity.x = 0;

        if (keystates[SDL_SCANCODE_A])
            positionComponent->velocity.x = -3.0f;

        if (keystates[SDL_SCANCODE_D])
            positionComponent->velocity.x = 3.0f;

        if (keystates[SDL_SCANCODE_SPACE])
        {
            std::cout << "space pressed, isGrounded: " << isGrounded << std::endl;
            if (isGrounded)
                positionComponent->velocity.y = -20.0f;
        }
    }

};