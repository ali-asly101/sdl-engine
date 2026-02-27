#pragma once
#include "Game.hpp"

class GameObject {
public:
	GameObject(const char* texturesheet, SDL_Renderer* ren, int x, int y);
	~GameObject();

	void Update();
	void Render();

private:
	int xpos;
	int ypos;

	SDL_Texture* objTexture;
	SDL_FRect srcRect, destRect;
	SDL_Renderer* renderer;
};