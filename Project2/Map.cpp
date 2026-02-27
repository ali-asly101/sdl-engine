#include "Map.h"
#include "TileComponent.h"
#include "Tiles.h"
#include "ECS.h"
#include "ColliderComponent.h"

SDL_Texture* TileComponent::texture = nullptr;  // <-- add this
Map::Map(SDL_Renderer* rend, int w, int h, Manager& manager)
    : renderer(rend), width(w), height(h), mapTexture(nullptr), tileSize(0), manager(manager) {}
Map::~Map() {}

void Map::loadMap(const char* tilemap, int ts)
{
    tileSize = ts;
    TileComponent::texture = TextureManager::LoadTexture(tilemap, Game::renderer);

    float tw, th;
    SDL_GetTextureSize(TileComponent::texture, &tw, &th); // <-- you deleted this line

    // build tiletype source rects from tileset image
    for (int y = 0; y < (int)th; y += tileSize) {
        for (int x = 0; x < (int)tw; x += tileSize) {
            Tile t = { (float)x, (float)y, (float)tileSize, (float)tileSize };
            std::cout << t.w << t.h << t.srcX << t.srcY << std::endl;
            tileTypes.push_back(t);
        }
    }

    const int EMPTY_TILE = -1;

    for (int row = 0; row < 10; row++) {
        for (int col = 0; col < 13; col++) {

            int index = map[row][col];

            // Skip empty tiles
            if (index == EMPTY_TILE)
                continue;

            // Optional safety check (prevents crashes)
            if (index < 0 || index >= tileTypes.size())
                continue;

            Tile& t = tileTypes[index];

            auto& tile(manager.addEntity());
            tile.setGroup(groupMap);

            tile.addComponent<TransformComponent>(
                (float)(col * tileSize),
                (float)(row * tileSize),
                tileSize,
                tileSize,
                1.0f
            );

            tile.addComponent<TileComponent>(
                col * tileSize,
                row * tileSize,
                t.srcX,
                t.srcY,
                tileSize
            );

            if (index == 2 || index == 3) {
                tile.addComponent<ColliderComponent>("tile");
                tile.setGroup(groupColliders);
            }
        }
    }
}