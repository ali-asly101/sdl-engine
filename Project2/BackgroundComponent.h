#pragma once
#include "Components.h"
struct BackgroundComponent : Component
{
	const char* filePath;
	SDL_Renderer* renderer;
	SDL_Texture* objTexture;
	int width, height;
	SDL_FRect srcRect, destRect;

	BackgroundComponent(const char* path, SDL_Renderer* ren,int width, int height)
		: filePath(path), renderer(ren), width(width), height(height) {}
	void init() override
	{
		objTexture = TextureManager::LoadTexture(filePath, renderer);
		// Set source rectangle (full texture)
		srcRect.x = 0;
		srcRect.y = 0;
		srcRect.w = (float)width;
		srcRect.h = (float)height;

		// Set destination rectangle (where it draws on screen)
		destRect.x = 0;
		destRect.y = 0;
		destRect.w = (float)width;
		destRect.h = (float)height;
	}
	void draw(float camX = 0, float camY = 0) override
	{
		SDL_FRect dest = destRect;
		dest.x -= camX;
		dest.y -= camY;

		SDL_RenderTexture(renderer, objTexture, &srcRect, &dest);
	};

};