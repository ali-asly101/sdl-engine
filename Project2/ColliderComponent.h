#pragma once
#include <string>
#include "Components.h"
#include <SDL3/SDL.h>
struct ColliderComponent : public Component
{
private:

	TransformComponent* transform;
public:
	SDL_Rect collider;
	std::string tag;

	ColliderComponent(std::string t) : tag(t) {};
	void init() override
	{
		if (!entity->hasComponent<TransformComponent>())
		{
			entity->addComponent<TransformComponent>();
		}

		transform = &entity->getComponent<TransformComponent>();
	}
	
	void update() override
	{
		collider.x = static_cast<int>(transform->position.x);
		collider.y = static_cast<int>(transform->position.y);
		collider.w = transform->width * static_cast<int>(transform->scale);
		collider.h = transform->height * static_cast<int>(transform->scale);
	}
};