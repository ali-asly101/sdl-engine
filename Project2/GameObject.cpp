#include "GameObject.h"
#include "TextureManager.h"
GameObject::GameObject(const char* texturesheet, SDL_Renderer* ren,int x, int y)
{
	renderer = ren;
	objTexture = TextureManager::LoadTexture(texturesheet, renderer);
	xpos = x;
	ypos = y;
}

void GameObject::Update()
{
	xpos++;
	ypos++;

	srcRect.h = 256;
	srcRect.w = 256;

	srcRect.x = 0;
	srcRect.y = 0;

	destRect.x = xpos;
	destRect.y = ypos;
	destRect.w = srcRect.w;
	destRect.h = srcRect.h;
};

void GameObject::Render()
{
	SDL_RenderTexture(renderer, objTexture, &srcRect, &destRect);
};

GameObject::~GameObject() {
	if (objTexture) {
		SDL_DestroyTexture(objTexture);
		objTexture = nullptr;
	}

}