#include "TextureManager.h"

SDL_Texture* TextureManager::LoadTexture(const char* texture, SDL_Renderer* ren) {
    SDL_Surface* tmpSurface = IMG_Load(texture);
    if (!tmpSurface) {
        SDL_Log("IMG_Load failed: %s", SDL_GetError());
        return nullptr;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(ren, tmpSurface);
    SDL_DestroySurface(tmpSurface);
    return tex;
}