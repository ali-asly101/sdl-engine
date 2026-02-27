#include "SolidBodyComponent.h"
#include "ActorComponent.h"
#include "Group.h"

// Same helpers as ActorComponent.cpp (in a real project, put these in a shared header)
static SDL_Rect getColliderAt(Entity* e, int offsetX = 0, int offsetY = 0)
{
    SDL_Rect r = e->getComponent<ColliderComponent>().collider;
    r.x += offsetX;
    r.y += offsetY;
    return r;
}

static bool rectsOverlap(const SDL_Rect& a, const SDL_Rect& b)
{
    return a.x < b.x + b.w &&
        a.x + a.w > b.x &&
        a.y < b.y + b.h &&
        a.y + a.h > b.y;
}

// ============================================================================
// SolidBodyComponent::move — Push and Carry actors, Celeste style
// ============================================================================
void SolidBodyComponent::move(float x, float y)
{
    extern Manager manager;

    xRemainder += x;
    yRemainder += y;
    int moveX = static_cast<int>(std::round(xRemainder));
    int moveY = static_cast<int>(std::round(yRemainder));

    if (moveX == 0 && moveY == 0)
        return;

    // ---- Step 1: Build the riding list BEFORE we move ----
    std::vector<Entity*> riding;
    auto actors = manager.getGroup(groupPlayers); // all actor entities
    for (auto* actor : actors)
    {
        if (!actor->hasComponent<ActorComponent>())
            continue;
        if (actor->getComponent<ActorComponent>().isRiding(entity))
            riding.push_back(actor);
    }

    // ---- Step 2: Make this solid non-collidable ----
    // So actors pushed/carried by us don't collide with us during their MoveX/MoveY
    collidable = false;

    auto& transform = entity->getComponent<TransformComponent>();
    auto& collider = entity->getComponent<ColliderComponent>();

    // ---- Step 3: X-axis movement ----
    if (moveX != 0)
    {
        xRemainder -= moveX;

        // Move the solid's position immediately
        transform.position.x += moveX;
        collider.collider.x = static_cast<int>(transform.position.x);

        SDL_Rect solidRect = getColliderAt(entity);

        for (auto* actor : actors)
        {
            if (!actor->hasComponent<ActorComponent>())
                continue;

            auto& actorComp = actor->getComponent<ActorComponent>();
            SDL_Rect actorRect = getColliderAt(actor);

            if (rectsOverlap(solidRect, actorRect))
            {
                // ---- PUSH ----
                // Push the actor so it's flush with our leading edge
                float pushAmount;
                if (moveX > 0)
                    pushAmount = static_cast<float>((solidRect.x + solidRect.w) - actorRect.x);
                else
                    pushAmount = static_cast<float>(solidRect.x - (actorRect.x + actorRect.w));

                actorComp.moveX(pushAmount, [&actorComp]() { actorComp.squish(); });
            }
            else if (std::find(riding.begin(), riding.end(), actor) != riding.end())
            {
                // ---- CARRY ----
                // Give the full movement amount, no collision callback
                actorComp.moveX(static_cast<float>(moveX), nullptr);
            }
        }
    }

    // ---- Step 4: Y-axis movement ----
    if (moveY != 0)
    {
        yRemainder -= moveY;

        transform.position.y += moveY;
        collider.collider.y = static_cast<int>(transform.position.y);

        SDL_Rect solidRect = getColliderAt(entity);

        for (auto* actor : actors)
        {
            if (!actor->hasComponent<ActorComponent>())
                continue;

            auto& actorComp = actor->getComponent<ActorComponent>();
            SDL_Rect actorRect = getColliderAt(actor);

            if (rectsOverlap(solidRect, actorRect))
            {
                // PUSH vertically
                float pushAmount;
                if (moveY > 0)
                    pushAmount = static_cast<float>((solidRect.y + solidRect.h) - actorRect.y);
                else
                    pushAmount = static_cast<float>(solidRect.y - (actorRect.y + actorRect.h));

                actorComp.moveY(pushAmount, [&actorComp]() { actorComp.squish(); });
            }
            else if (std::find(riding.begin(), riding.end(), actor) != riding.end())
            {
                // CARRY vertically
                actorComp.moveY(static_cast<float>(moveY), nullptr);
            }
        }
    }

    // ---- Step 5: Re-enable collisions ----
    collidable = true;
}