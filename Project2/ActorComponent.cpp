#include "ActorComponent.h"
#include "SolidBodyComponent.h"
#include "Group.h"

// Helper: get the AABB collider rect for an entity, optionally offset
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
// ActorComponent implementation
// ============================================================================

bool ActorComponent::isRiding(Entity* solid)
{
    // Default: actor is riding if its bottom edge is exactly at solid's top
    SDL_Rect actorRect = getColliderAt(entity, 0, 1); // check 1px below
    SDL_Rect solidRect = getColliderAt(solid);
    return rectsOverlap(actorRect, solidRect);
}

void ActorComponent::squish()
{
    // Default: destroy the actor when squeezed between solids
    // Override this for different behavior (e.g., pop the player out)
    entity->destroy();
}

bool ActorComponent::collidesWithSolidAt(int offsetX, int offsetY)
{
    // Get our own manager through the entity
    // We check against all entities in the groupColliders group
    // that have a SolidBodyComponent and are collidable
    SDL_Rect actorRect = getColliderAt(entity, offsetX, offsetY);

    // We need access to the manager — stored on the entity's manager pointer
    // For now, we iterate the colliders group. You'll need to pass a reference
    // to the manager or store it. Here we use a global/extern approach.
    extern Manager manager;

    auto solids = manager.getGroup(groupColliders);
    for (auto* solid : solids)
    {
        // Skip non-solid entities (tiles without SolidBodyComponent are static solids)
        // Static tiles are always collidable
        if (solid->hasComponent<SolidBodyComponent>())
        {
            if (!solid->getComponent<SolidBodyComponent>().collidable)
                continue;
        }

        SDL_Rect solidRect = getColliderAt(solid);
        if (rectsOverlap(actorRect, solidRect))
            return true;
    }
    return false;
}

bool ActorComponent::isOnGround()
{
    return collidesWithSolidAt(0, 1);
}

// ============================================================================
// MoveX — The heart of Celeste physics
// ============================================================================
// Accumulate fractional movement, then move 1 pixel at a time.
// At each pixel step, check for solids ahead. If clear, advance.
// If blocked, call the collision callback and stop.
// ============================================================================
void ActorComponent::moveX(float amount, CollisionCallback onCollide)
{
    xRemainder += amount;
    int move = static_cast<int>(std::round(xRemainder));

    if (move == 0)
        return;

    xRemainder -= move;
    int sign = (move > 0) ? 1 : -1;

    auto& transform = entity->getComponent<TransformComponent>();
    auto& collider = entity->getComponent<ColliderComponent>();

    while (move != 0)
    {
        if (!collidesWithSolidAt(sign, 0))
        {
            // No solid ahead — advance 1 pixel
            transform.position.x += sign;
            collider.collider.x = static_cast<int>(transform.position.x);
            move -= sign;
        }
        else
        {
            // Hit a solid — invoke callback and stop
            if (onCollide)
                onCollide();
            break;
        }
    }
}

// ============================================================================
// MoveY — Same logic, vertical axis
// ============================================================================
void ActorComponent::moveY(float amount, CollisionCallback onCollide)
{
    yRemainder += amount;
    int move = static_cast<int>(std::round(yRemainder));

    if (move == 0)
        return;

    yRemainder -= move;
    int sign = (move > 0) ? 1 : -1;

    auto& transform = entity->getComponent<TransformComponent>();
    auto& collider = entity->getComponent<ColliderComponent>();

    while (move != 0)
    {
        if (!collidesWithSolidAt(0, sign))
        {
            transform.position.y += sign;
            collider.collider.y = static_cast<int>(transform.position.y);
            move -= sign;
        }
        else
        {
            if (onCollide)
                onCollide();
            break;
        }
    }
}