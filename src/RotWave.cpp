#include "RotWave.h"
#include "ParticleSystem.h"
#include <algorithm>
#include <cmath>

RotWave::RotWave(float initialGroundY, float riseSpeed, float maxRiseY)
    : m_currentY(initialGroundY),
      m_startY(initialGroundY),
      m_maxRiseY(maxRiseY),
      m_riseSpeed(riseSpeed),
      m_currentX(-320.0f),
      m_creepSpeedX(45.0f),
      m_waveTimer(0.0f) {}

void RotWave::Configure(float groundY, float riseSpeed, float maxRiseY, float creepSpeedX) {
    m_startY = groundY;
    m_currentY = groundY;
    m_riseSpeed = riseSpeed;
    m_maxRiseY = maxRiseY;
    m_creepSpeedX = creepSpeedX;
    m_currentX = -320.0f;
    m_waveTimer = 0.0f;
}

void RotWave::Reset(float groundY) {
    m_startY = groundY;
    m_currentY = groundY;
    m_currentX = -320.0f;
    m_waveTimer = 0.0f;
}

void RotWave::Update(float dt, Vector2 playerPos) {
    m_waveTimer += dt;

    if (m_currentY > m_maxRiseY) {
        m_currentY = std::max(m_maxRiseY, m_currentY - m_riseSpeed * dt);
    }

    m_currentX += m_creepSpeedX * dt;
    if (playerPos.x - m_currentX > 900.0f) {
        m_currentX = playerPos.x - 900.0f;
    }

    const float emitStartX = playerPos.x - 500.0f;
    ParticleSystem::GetInstance().EmitSporeFog({ emitStartX, m_currentY }, 1000.0f);
}

bool RotWave::IsSubmerged(Vector2 playerPos, Vector2 playerSize) const {
    if (playerPos.y + playerSize.y >= m_currentY) {
        return true;
    }
    if (m_creepSpeedX > 0.0f && playerPos.x + playerSize.x <= m_currentX) {
        return true;
    }
    return false;
}

void RotWave::Draw(const Camera2D& camera) const {
    const float viewLeft = camera.target.x - 900.0f;
    const float viewRight = camera.target.x + 900.0f;
    const float viewBottom = m_currentY + 750.0f;

    constexpr int steps = 56;
    const float stepWidth = (viewRight - viewLeft) / static_cast<float>(steps);

    // 1. Soft atmospheric toxic haze above crest
    DrawRectangleGradientV(static_cast<int>(viewLeft), static_cast<int>(m_currentY - 56.0f),
                           static_cast<int>(viewRight - viewLeft), 56,
                           BLANK, Color{ 112, 40, 145, 90 });

    // 2. Smooth filled wave surface & deep rot mass
    for (int i = 0; i < steps; ++i) {
        const float x1 = viewLeft + i * stepWidth;
        const float x2 = x1 + stepWidth + 0.5f;
        const float wave1 = std::sin(m_waveTimer * 2.8f + x1 * 0.018f) * 10.0f + std::cos(m_waveTimer * 1.9f + x1 * 0.032f) * 4.0f;
        const float wave2 = std::sin(m_waveTimer * 2.8f + x2 * 0.018f) * 10.0f + std::cos(m_waveTimer * 1.9f + x2 * 0.032f) * 4.0f;

        const Vector2 top1 = { x1, m_currentY + wave1 };
        const Vector2 top2 = { x2, m_currentY + wave2 };
        const Vector2 bot1 = { x1, viewBottom };
        const Vector2 bot2 = { x2, viewBottom };

        DrawTriangle(top1, bot1, top2, Color{ 34, 14, 48, 232 });
        DrawTriangle(top2, bot1, bot2, Color{ 34, 14, 48, 232 });

        // Bioluminescent dual crest
        DrawLineEx(top1, top2, 4.5f, Color{ 152, 68, 193, 255 });
        DrawLineEx({ top1.x, top1.y - 2.5f }, { top2.x, top2.y - 2.5f }, 2.0f, Color{ 56, 224, 128, 215 });
    }

    // 3. Trailing Rot Wall on the left (only when horizontal pursuit is enabled)
    if (m_creepSpeedX > 0.0f) {
        const float wallTop = m_currentY - 1100.0f;
        const float wallHeight = viewBottom - wallTop;
        DrawRectangleRec({ m_currentX - 550.0f, wallTop, 550.0f, wallHeight }, Color{ 25, 10, 38, 235 });
        DrawRectangleGradientH(static_cast<int>(m_currentX), static_cast<int>(wallTop),
                               46, static_cast<int>(wallHeight),
                               Color{ 145, 72, 185, 120 }, BLANK);
        DrawLineEx({ m_currentX, wallTop }, { m_currentX, viewBottom }, 5.0f, Color{ 170, 95, 210, 230 });
    }
}
