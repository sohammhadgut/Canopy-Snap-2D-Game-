#include "BreakableBarrier.h"
#include "ParticleSystem.h"
#include <algorithm>
#include <cmath>

BreakableBarrier::BreakableBarrier(Vector2 position, Vector2 size, BarrierType type)
    : Entity(position, size, EntityType::BARRIER),
      m_barrierType(type),
      m_isBroken(false),
      m_shakeTimer(0.0f) {}

void BreakableBarrier::Reset() {
    m_isBroken = false;
    m_shakeTimer = 0.0f;
    Activate();
}

void BreakableBarrier::TriggerHitShake() {
    m_shakeTimer = 0.22f;
}

void BreakableBarrier::Break() {
    if (m_isBroken) return;
    m_isBroken = true;
    m_active = false;

    const Vector2 center = { m_position.x + m_size.x * 0.5f, m_position.y + m_size.y * 0.5f };
    if (m_barrierType == BarrierType::BRITTLE_WOOD) {
        ParticleSystem::GetInstance().EmitWoodSplinters(center, 30);
    } else {
        ParticleSystem::GetInstance().EmitBurst(center, 25, Color{ 142, 68, 173, 255 }, 120.0f, 340.0f, 0.45f);
    }
}

void BreakableBarrier::Update(float dt) {
    if (m_shakeTimer > 0.0f) {
        m_shakeTimer = std::max(0.0f, m_shakeTimer - dt);
    }
}

void BreakableBarrier::Draw() {
    if (m_isBroken) return;

    Rectangle bounds = GetBounds();
    if (m_shakeTimer > 0.0f) {
        bounds.x += std::sin(m_shakeTimer * 85.0f) * 3.5f * (m_shakeTimer / 0.22f);
    }

    if (m_barrierType == BarrierType::BRITTLE_WOOD) {
        DrawRectangleRec(bounds, Color{ 101, 67, 33, 255 });
        DrawRectangleLinesEx(bounds, 2.0f, Color{ 70, 45, 20, 255 });

        for (float y = bounds.y + 6.0f; y < bounds.y + bounds.height - 4.0f; y += 14.0f) {
            DrawLineEx({ bounds.x + 4.0f, y }, { bounds.x + bounds.width - 4.0f, y + 5.0f }, 2.0f, Color{ 50, 30, 15, 255 });
            DrawLineEx({ bounds.x + 8.0f, y + 2.0f }, { bounds.x + bounds.width - 8.0f, y + 3.0f }, 1.0f, Color{ 230, 140, 45, 200 });
        }
    } else {
        DrawRectangleRec(bounds, Color{ 75, 0, 130, 240 });
        DrawRectangleLinesEx(bounds, 2.0f, Color{ 138, 43, 226, 255 });

        for (float x = bounds.x + 6.0f; x < bounds.x + bounds.width; x += 16.0f) {
            DrawTriangle({ x, bounds.y }, { x + 8.0f, bounds.y - 10.0f }, { x + 16.0f, bounds.y }, Color{ 220, 20, 60, 255 });
            DrawTriangle({ x, bounds.y + bounds.height }, { x + 16.0f, bounds.y + bounds.height }, { x + 8.0f, bounds.y + bounds.height + 10.0f }, Color{ 220, 20, 60, 255 });
        }
    }
}

void BreakableBarrier::DrawDebug() const {
    if (!m_isBroken) {
        DrawRectangleLinesEx(GetBounds(), 1.0f, ORANGE);
    }
}
