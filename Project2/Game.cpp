// Game.cpp — Updated to use Celeste-style physics
#include "Game.hpp"
#include <iostream>
#include "TextureManager.h"
#include "Map.h"
#include "ECS.h"
#include "Components.h"
#include "ColliderComponent.h"
#include "ActorComponent.h"
#include "SolidBodyComponent.h"
#include "PlayerController.h"
#include "Camera.h"
#include "WeaponComponent.h"
#include "BackgroundComponent.h"

Map* map;
Game::Game() : isRunning(false), window(nullptr) {}
Game::~Game() { cleanUp(); }
SDL_Event Game::event;
SDL_Renderer* Game::renderer;
float g_camX = 0.0f;
float g_camY = 0.0f;
Manager manager;
auto& newPlayer(manager.addEntity());
auto& coin(manager.addEntity());
auto& weapon(manager.addEntity());
auto& backgroundImage(manager.addEntity());

bool Game::running() { return isRunning; }

void Game::init(const char* title, int width, int height, int posx, int posy, bool fullscreen)
{
    Camera camera(800, 600);
    int flags = fullscreen ? SDL_WINDOW_FULLSCREEN : 0;

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cout << "SDL_Init Error: " << SDL_GetError() << "\n";
        return;
    }

    window = SDL_CreateWindow(title, width, height, flags);
    if (!window) {
        std::cout << "SDL_CreateWindow Error: " << SDL_GetError() << "\n";
        SDL_Quit();
        return;
    }

    renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        std::cout << "SDL_CreateRenderer Error: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return;
    }

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    isRunning = true;

    // Load tilemap — tiles go into groupColliders as static solids
    map = new Map(renderer, 800, 600, manager);
    map->loadMap("assets/tileset.png", 64);

    // Player setup:
    // 1. TransformComponent — position and dimensions
    // 2. SpriteComponent   — rendering
    // 3. ColliderComponent  — AABB hitbox
    // 4. ActorComponent     — Celeste-style 1px movement + solid checks
    // 5. PlayerController   — input, velocity, gravity (calls actor.moveX/moveY)
    newPlayer.addComponent<TransformComponent>(64, 100, 64, 64, 1.0f);
    newPlayer.addComponent<SpriteComponent>(renderer, "assets/newnormal.png");
    newPlayer.addComponent<ColliderComponent>("player");
    newPlayer.addComponent<ActorComponent>();       // <-- NEW
    newPlayer.addComponent<PlayerController>();      // <-- replaces KeyboardController
    newPlayer.setGroup(groupPlayers);

    // Coin (also an actor if it needs to interact with solids, otherwise leave as-is)
    coin.addComponent<TransformComponent>(64, 25, 32, 32, 1.0f);
    coin.addComponent<SpriteComponent>(renderer, "assets/jewcoin.png");
    coin.addComponent<ColliderComponent>("coin");
    coin.setGroup(groupColliders);

    weapon.addComponent<TransformComponent>(0, 0, 32, 32, 1.0f);
    weapon.addComponent<SpriteComponent>(renderer, "assets/dickgun.png");
    weapon.addComponent<WeaponComponent>(static_cast<Entity*>(&newPlayer));
    weapon.setGroup(groupPlayers);

    backgroundImage.addComponent<BackgroundComponent>("assets/pixelbackground.png", renderer, 800, 600);
    backgroundImage.setGroup(groupBackground);
}

void Game::handleEvents()
{
    if (SDL_PollEvent(&event))
    {
        if (event.type == SDL_EVENT_QUIT)
            isRunning = false;
    }
}

void Game::update()
{
    // That's it. No manual collision resolution here anymore.
    // PlayerController calls actor.moveX/moveY which handles everything.
    manager.update();
    manager.refresh();

}

void Game::render()
{
    SDL_RenderClear(renderer);

    auto& pt = newPlayer.getComponent<TransformComponent>();
    float targetX = pt.position.x + pt.width / 2.0f - 400;
    float targetY = pt.position.y + pt.height / 2.0f - 300;

    static float camX = targetX;
    static float camY = targetY;

    camX += (targetX - camX) * 0.1f;
    camY += (targetY - camY) * 0.1f;

    // Clamp to map bounds (adjust to your map size)
    int mapWidth = 25 * 64;   // columns * tileSize
    int mapHeight = 20 * 64;  // rows * tileSize
    if (camX < 0) camX = 0;
    if (camY < 0) camY = 0;
    if (camX > mapWidth - 800) camX = mapWidth - 800;
    if (camY > mapHeight - 600) camY = mapHeight - 600;

    float drawCamX = std::round(camX);
    float drawCamY = std::round(camY);

    g_camX = drawCamX;
    g_camY = drawCamY;
    for (auto& t : manager.getGroup(groupBackground)) t->draw(g_camX, g_camY);
    for (auto& t : manager.getGroup(groupMap))       t->draw(g_camX, g_camY);
    for (auto& t : manager.getGroup(groupColliders)) t->draw(g_camX, g_camY);
    for (auto& p : manager.getGroup(groupPlayers))   p->draw(g_camX, g_camY);

    SDL_RenderPresent(renderer);
}

void Game::cleanUp()
{
    delete map;
    if (renderer) { SDL_DestroyRenderer(renderer); renderer = nullptr; }
    if (window) { SDL_DestroyWindow(window); window = nullptr; }
    SDL_Quit();
}