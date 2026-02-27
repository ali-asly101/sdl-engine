#pragma once
#include "ECS.h"
#include "TextureManager.h"
#include "Vector2D.h"
#include "Camera.h"
struct TransformComponent : public Component
{
    Vector2D position;
    Vector2D velocity;
    int width, height;
    float scale;

    TransformComponent()
    {
        position.x = 0;
        position.y = 0;
        velocity.x = 0;
        velocity.y = 0;
        width = 32;
        height = 32;
        scale = 1.0f;
    }

    TransformComponent(float x, float y, int w, int h, float s)
    {
        position.x = x;
        position.y = y;
        velocity.x = 0;
        velocity.y = 0;
        width = w;
        height = h;
        scale = s;
    }

    void setPos(float x, float y)
    {
        position.x = x;
        position.y = y;
    }
};


struct SpriteComponent : public Component
{
    SDL_Renderer* renderer;
    SDL_Texture* objTexture;
    int width, height;
    SDL_FRect srcRect, destRect;
    TransformComponent* transform;
    float angle = 0.0f;
    SDL_FPoint pivot = { 0, 0 };
    SDL_FlipMode flip = SDL_FLIP_NONE;
    SpriteComponent(SDL_Renderer* ren, const char* texturesheet)
    {
        renderer = ren;
        objTexture = TextureManager::LoadTexture(texturesheet, renderer);
        if (!objTexture) std::cout << "TEXTURE FAILED" << std::endl;

    }
    void init() override
    {
        transform = &entity->getComponent<TransformComponent>();
        width = transform->width;
        height = transform->height;
    }
    void loadTexture(const char* texturesheet)
    {
        objTexture = TextureManager::LoadTexture(texturesheet, renderer);
        if (!objTexture) std::cout << "TEXTURE FAILED" << std::endl;
        
    }
    void update() override
    {

        srcRect.x = 0;
        srcRect.y = 0;
        srcRect.w = width;
        srcRect.h = height;

        destRect.x = transform->position.x;
        destRect.y = transform->position.y;
        destRect.w = width * static_cast<int>(transform->scale);
        destRect.h = height * static_cast<int>(transform->scale);

    }
    void draw(float camX = 0, float camY = 0) override
    {
        SDL_FRect dest = destRect;
        dest.x -= camX;
        dest.y -= camY;

        if (angle != 0.0f)
            SDL_RenderTextureRotated(renderer, objTexture, &srcRect, &dest, angle, &pivot, flip);
        else
            SDL_RenderTexture(renderer, objTexture, &srcRect, &dest);
    }


};