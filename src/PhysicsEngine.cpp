#include "PhysicsEngine.h"
#include <algorithm>

PhysicsEngine::PhysicsEngine(float gravity, float maxFallSpeed)
    : m_gravity(gravity), m_maxFallSpeed(maxFallSpeed) {}

bool PhysicsEngine::CheckAABB(const Rectangle& a, const Rectangle& b) {
    return CheckCollisionRecs(a, b);
}

void PhysicsEngine::ApplyGravity(Entity* entity, float dt) {
    if (!entity) return;

    Vector2 vel = entity->GetVelocity();
    vel.y = std::min(vel.y + m_gravity * dt, m_maxFallSpeed);
    entity->SetVelocity(vel);
}

void PhysicsEngine::UpdateEntityPhysics(Entity* entity, const std::vector<Platform*>& platforms, float dt) {
    if (!entity || !entity->IsActive()) return;

    entity->ResetCollisionFlags();
    ResolveHorizontal(entity, platforms, dt);
    ResolveVertical(entity, platforms, dt);
}

void PhysicsEngine::ResolveHorizontal(Entity* entity, const std::vector<Platform*>& platforms, float dt) {
    Vector2 pos = entity->GetPosition();
    Vector2 vel = entity->GetVelocity();
    const Vector2 size = entity->GetSize();

    float targetX = pos.x + vel.x * dt;
    Rectangle nextXRect = { targetX, pos.y, size.x, size.y };

    for (const auto* plat : platforms) {
        if (!plat || !plat->IsActive()) continue;
        if (plat->GetPlatformType() == PlatformType::ONE_WAY) continue;

        const Rectangle platRect = plat->GetBounds();
        if (CheckAABB(nextXRect, platRect)) {
            if (vel.x > 0.0f) {
                targetX = platRect.x - size.x;
                vel.x = 0.0f;
                entity->SetWallRight(true);
            } else if (vel.x < 0.0f) {
                targetX = platRect.x + platRect.width;
                vel.x = 0.0f;
                entity->SetWallLeft(true);
            }
            nextXRect.x = targetX;
        }
    }

    pos.x = targetX;
    entity->SetPosition(pos);
    entity->SetVelocity(vel);
}

void PhysicsEngine::ResolveVertical(Entity* entity, const std::vector<Platform*>& platforms, float dt) {
    Vector2 pos = entity->GetPosition();
    Vector2 vel = entity->GetVelocity();
    const Vector2 size = entity->GetSize();

    float targetY = pos.y + vel.y * dt;
    Rectangle nextYRect = { pos.x, targetY, size.x, size.y };

    for (const auto* plat : platforms) {
        if (!plat || !plat->IsActive()) continue;

        const Rectangle platRect = plat->GetBounds();

        if (plat->GetPlatformType() == PlatformType::ONE_WAY) {
            const float previousFeetY = pos.y + size.y;
            const float newFeetY = targetY + size.y;

            if (vel.y >= 0.0f && previousFeetY <= platRect.y + 6.0f && newFeetY >= platRect.y) {
                if (pos.x + size.x > platRect.x && pos.x < platRect.x + platRect.width) {
                    targetY = platRect.y - size.y;
                    vel.y = 0.0f;
                    entity->SetGrounded(true);
                    nextYRect.y = targetY;
                }
            }
        } else if (CheckAABB(nextYRect, platRect)) {
            if (vel.y >= 0.0f) {
                targetY = platRect.y - size.y;
                vel.y = 0.0f;
                entity->SetGrounded(true);

                if (plat->GetPlatformType() == PlatformType::MOVING) {
                    const Vector2 platVel = plat->GetPlatformVelocity();
                    pos.x += platVel.x * dt;
                    targetY += platVel.y * dt;
                }
            } else {
                targetY = platRect.y + platRect.height;
                vel.y = 0.0f;
                entity->SetCeilingHit(true);
            }
            nextYRect.y = targetY;
        }
    }

    pos.y = targetY;
    entity->SetPosition(pos);
    entity->SetVelocity(vel);
}
