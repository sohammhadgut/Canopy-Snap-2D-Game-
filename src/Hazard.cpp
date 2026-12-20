#include "Hazard.h"
#include "ResourceManager.h"
#include <algorithm>
#include <cmath>

Hazard::Hazard(Vector2 position, Vector2 size, HazardType type)
    : Entity(position, size, EntityType::HAZARD),
      m_hazardType(type),
      m_animTimer(0.0f),
      m_startPos(position),
      m_endPos(position),
      m_moveSpeed(0.0f),
      m_movingToEnd(true),
      m_dropTriggerY(0.0f),
      m_dropResetY(0.0f),
      m_fallSpeed(0.0f),
      m_climbSpeedThreshold(0.0f),
      m_dropOnFastClimb(false),
      m_isDropping(false) {}

Hazard::Hazard(Vector2 startPos, Vector2 endPos, Vector2 size, float speed)
    : Entity(startPos, size, EntityType::HAZARD),
      m_hazardType(HazardType::THORN_CLUSTER),
      m_animTimer(0.0f),
      m_startPos(startPos),
      m_endPos(endPos),
      m_moveSpeed(speed),
      m_movingToEnd(true),
      m_dropTriggerY(0.0f),
      m_dropResetY(0.0f),
      m_fallSpeed(0.0f),
      m_climbSpeedThreshold(0.0f),
      m_dropOnFastClimb(false),
      m_isDropping(false) {}

void Hazard::Reset() {
    m_position = m_startPos;
    m_movingToEnd = true;
    m_isDropping = false;
    Activate();
}

void Hazard::SetDropTrigger(float triggerY, float resetY, float fallSpeed, float climbSpeedThreshold) {
    m_dropOnFastClimb = true;
    m_dropTriggerY = triggerY;
    m_dropResetY = resetY;
    m_fallSpeed = fallSpeed;
    m_climbSpeedThreshold = climbSpeedThreshold;
}

void Hazard::TryTriggerDrop(Vector2 playerPosition, Vector2 playerVelocity) {
    if (m_dropOnFastClimb && !m_isDropping &&
        std::abs(playerPosition.x - m_position.x) <= 320.0f &&
        playerPosition.y <= m_dropTriggerY && playerVelocity.y <= -m_climbSpeedThreshold) {
        m_isDropping = true;
    }
}

void Hazard::Update(float dt) {
    m_animTimer += dt;
    if (m_isDropping) {
        m_position.y += m_fallSpeed * dt;
        if (m_position.y >= m_dropResetY) {
            m_position = m_startPos;
            m_isDropping = false;
        }
        return;
    }
    if (m_moveSpeed <= 0.0f) return;

    const Vector2 target = m_movingToEnd ? m_endPos : m_startPos;
    const Vector2 delta = Vector2Subtract(target, m_position);
    const float distance = Vector2Length(delta);
    const float step = m_moveSpeed * dt;
    if (distance <= step) {
        m_position = target;
        m_movingToEnd = !m_movingToEnd;
    } else {
        m_position = Vector2Add(m_position, Vector2Scale(Vector2Normalize(delta), step));
    }
}

void Hazard::Draw() {
    const Rectangle bounds = GetBounds();

    if (m_hazardType == HazardType::THORN_CLUSTER) {
        Texture2D& thorns = ResourceManager::GetInstance().GetTexture("thorn_cluster");
        if (thorns.id != 0) {
            // Subtle danger base so hitboxes are 100% readable, including tall vertical walls
            DrawRectangleRec(bounds, Color{ 42, 14, 24, 215 });

            // Tile thorn sprites both horizontally and vertically to cover the full hitbox
            const float spriteW = 48.0f;
            const float spriteH = 42.0f;
            const float stepX = std::max(28.0f, spriteW - 8.0f);
            const float stepY = std::max(26.0f, spriteH - 8.0f);

            const Color tint = m_dropOnFastClimb
                ? Color{ 255, static_cast<unsigned char>(210 + std::sin(m_animTimer * 10.0f) * 35.0f), 195, 255 }
                : WHITE;

            for (float y = bounds.y; y < bounds.y + bounds.height; y += stepY) {
                const float drawH = std::min(spriteH, bounds.y + bounds.height - y);
                const float srcH = static_cast<float>(thorns.height) * (drawH / spriteH);
                for (float x = bounds.x; x < bounds.x + bounds.width; x += stepX) {
                    const float drawW = std::min(spriteW, bounds.x + bounds.width - x);
                    const float srcW = static_cast<float>(thorns.width) * (drawW / spriteW);
                    const Rectangle source = { 0.0f, 0.0f, srcW, srcH };
                    const Rectangle destination = { x, y, drawW, drawH };
                    DrawTexturePro(thorns, source, destination, { 0.0f, 0.0f }, 0.0f, tint);
                }
            }
            DrawRectangleLinesEx(bounds, 1.0f, Color{ 165, 38, 68, 175 });
        } else {
            DrawRectangleRec(bounds, Color{ 38, 20, 28, 240 });
            DrawRectangleLinesEx(bounds, 1.5f, Color{ 210, 45, 70, 255 });
        }
    } else {
        DrawRectangleRec(bounds, Color{ 44, 62, 80, 255 });
        DrawCircleV({ bounds.x + bounds.width * 0.5f, bounds.y + bounds.height * 0.5f },
                    bounds.height * 0.4f, Color{ 142, 68, 173, 255 });
    }
}

void Hazard::DrawDebug() const {
    DrawRectangleLinesEx(GetBounds(), 1.0f, RED);
}
