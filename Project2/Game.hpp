// Game.hpp
#ifndef Game_hpp
#define Game_hpp
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
extern bool isGrounded;  // declare it extern in the header
class Game {
public:
    Game();
    ~Game();
    
    void init(const char* title, int width, int height, int posx, int posy, bool fullscreen);
    void handleEvents();
    void update();
    void render();
    bool running();
    static SDL_Event event;
    static SDL_Renderer* renderer;
private:
    void cleanUp(); // internal helper

private:
    int cnt;
    bool isRunning;
    SDL_Window* window;
};
#endif
