#pragma once
#include "Components.h"
#include <SDL3/SDL.h>
struct TileComponent : public Component
{
    static SDL_Texture* texture;  // shared across ALL tiles
    TransformComponent* transform;
    SpriteComponent* sprite;
    SDL_FRect srcRect, destRect;
    int tileID;
    char* path;

    TileComponent() = default;

    TileComponent(int x, int y, int srcX, int srcY, int tileSize)
    {
        destRect.x = x;
        destRect.y = y;
        destRect.w = tileSize;
        destRect.h = tileSize;

        srcRect.x = srcX;
        srcRect.y = srcY;
        srcRect.w = tileSize;
        srcRect.h = tileSize;
    }
    void draw(float camX = 0, float camY = 0) override
    {
        SDL_FRect dest = destRect;
        dest.x -= camX;
        dest.y -= camY;
        SDL_RenderTexture(Game::renderer, texture, &srcRect, &dest);
    }
};