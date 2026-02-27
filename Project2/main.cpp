// main.cpp
#include "Game.hpp"

int main()
{
    const int FPS = 60;
    const int frameDelay = 1000 / FPS;

    Uint32 frameStart;
    int frameTime;

    Game game;
    game.init("Test", 800, 600, 0, 0, false);

    while (game.running()) {
        frameStart = SDL_GetTicks();
        game.handleEvents();
        game.update();
        game.render();

        frameTime = SDL_GetTicks() - frameStart;
        if (frameDelay > frameTime) {
            SDL_Delay(frameDelay - frameTime);
        }
    }

    return 0; // destructor calls cleanUp automatically
}
