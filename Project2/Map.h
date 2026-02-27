#pragma once
#include "TextureManager.h"
#include "ECS.h"        // <-- ADD THIS, defines Manager
#include <vector>
#include "Tiles.h"

class Map {
public:
    Map(SDL_Renderer* rend, int w, int h, Manager& manager);
    ~Map();
    void loadMap(const char* tilemap, int tileSize);

private:
    Manager& manager;   // <-- moved to private
    SDL_Texture* mapTexture;
    SDL_Renderer* renderer;
    int width, height;
    int tileSize;
    std::vector<Tile> tileTypes;

    int map[10][13] = {

        {3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3},
        {3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3},
        {3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3},
        {3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3},
        {3, -1, -1, -1, -1,  2, -1, -1, -1, -1, -1, -1, 3},
        {3, -1, -1, -1, -1,  2,  2, -1, -1, -1, -1, -1, 3},
        {3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3},
        {3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3},
        {3,  2, -1, -1, -1, -1, -1, -1, -1, -1,  2,  2, 3},
        {3,  3,  3,  3,  2,  2,  2,  3,  3,  3,  3,  3, 3}

    };
};