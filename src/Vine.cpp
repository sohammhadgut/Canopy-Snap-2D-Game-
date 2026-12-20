#include "Vine.h"
#include "ParticleSystem.h"
#include <algorithm>
#include <cmath>

Vine::Vine(Vector2 anchorPos, float length)
    : Entity(anchorPos, { 24.0f, length }, EntityType::VINE),
      m_anchorPos(anchorPos),
      m_length(length),
      m_angle(0.0f),
      m_angularVelocity(0.0f),
      m_isAttached(false),
      m_isGrabCandidate(false),
      m_idleTimer(anchorPos.x * 0.013f) {}

void Vine::Reset() {
    m_angle = 0.0f;
    m_angularVelocity = 0.0f;
    m_isAttached = false;
    m_isGrabCandidate = false;
}

Vector2 Vine::GetTipPosition() const {
    return {
        m_anchorPos.x + std::sin(m_angle) * m_length,
        m_anchorPos.y + std::cos(m_angle) * m_length
    };
}

bool Vine::CanGrab(Vector2 pos, float reachRadius) const {
    const Vector2 tip = GetTipPosition();
    const float dx = pos.x - tip.x;
    const float dy = pos.y - tip.y;
    return (dx * dx + dy * dy) <= (reachRadius * reachRadius);
}

void Vine::AttachPlayer(Vector2 playerVel) {
    m_isAttached = true;

    const float vTangent = playerVel.x * std::cos(m_angle) - playerVel.y * std::sin(m_angle);
    m_angularVelocity = std::clamp(vTangent / m_length, -9.0f, 9.0f);
}

void Vine::DetachPlayer() {
    m_isAttached = false;
}

void Vine::ApplyPumpTorque(float direction, float dt) {
    if (!m_isAttached || direction == 0.0f) return;

    constexpr float pumpAccel = 10.0f;
    if ((direction > 0.0f && m_angularVelocity >= -0.5f) ||
        (direction < 0.0f && m_angularVelocity <= 0.5f)) {
        m_angularVelocity += direction * pumpAccel * dt;
    } else {
        m_angularVelocity += direction * (pumpAccel * 0.55f) * dt;
    }

    m_angularVelocity = std::clamp(m_angularVelocity, -8.5f, 8.5f);
}

Vector2 Vine::CalculateReleaseVelocity(bool* outSweetSpot) const {
    const float linearSpeed = m_angularVelocity * m_length;
    Vector2 launchVel = {
        std::cos(m_angle) * linearSpeed,
        -std::sin(m_angle) * linearSpeed
    };

    bool isSweet = false;
    if (std::abs(linearSpeed) > 310.0f && launchVel.y < -45.0f) {
        isSweet = true;
        launchVel.x *= 1.30f;
        launchVel.y *= 1.35f;
    }

    if (outSweetSpot) {
        *outSweetSpot = isSweet;
    }
    return launchVel;
}

void Vine::Update(float dt) {
    constexpr float gravity = 1100.0f;
    m_idleTimer += dt;

    if (m_isAttached) {
        const float angularAccel = -(gravity / m_length) * std::sin(m_angle);
        m_angularVelocity += angularAccel * dt;
        m_angularVelocity *= ExpDampFactor(0.14f, dt);
        m_angle += m_angularVelocity * dt;

        if (std::abs(m_angularVelocity * m_length) > 350.0f) {
            const Vector2 tip = GetTipPosition();
            ParticleSystem::GetInstance().EmitTrail(
                tip,
                { std::cos(m_angle) * m_angularVelocity * 0.5f, -std::sin(m_angle) * m_angularVelocity * 0.5f },
                Color{ 46, 204, 113, 200 },
                4.0f,
                0.2f
            );
        }
    } else if (std::abs(m_angularVelocity) > 0.08f || std::abs(m_angle) > 0.05f) {
        const float angularAccel = -(gravity / m_length) * std::sin(m_angle);
        m_angularVelocity += angularAccel * dt;
        m_angularVelocity *= ExpDampFactor(1.8f, dt);
        m_angle += m_angularVelocity * dt;
    } else {
        m_angle = std::sin(m_idleTimer * 1.8f) * 0.08f;
        m_angularVelocity = 0.0f;
    }

    if (m_angle > 1.55f) {
        m_angle = 1.55f;
        m_angularVelocity = -std::abs(m_angularVelocity) * 0.5f;
    } else if (m_angle < -1.55f) {
        m_angle = -1.55f;
        m_angularVelocity = std::abs(m_angularVelocity) * 0.5f;
    }

    const Vector2 tip = GetTipPosition();
    m_position = { std::min(m_anchorPos.x, tip.x) - 10.0f, m_anchorPos.y };
    m_size = { std::abs(tip.x - m_anchorPos.x) + 20.0f, m_length + 20.0f };
}

void Vine::Draw() {
    const Vector2 tip = GetTipPosition();

    // 1. Anchor knot to branch
    DrawCircleV(m_anchorPos, 6.5f, Color{ 40, 25, 12, 255 });
    DrawCircleV(m_anchorPos, 4.0f, Color{ 90, 58, 28, 255 });

    // 2. Multi-segment curved vine rope
    constexpr int segments = 14;
    Vector2 prevPt = m_anchorPos;

    for (int i = 1; i <= segments; ++i) {
        const float t = static_cast<float>(i) / segments;
        const float currentAngle = m_angle * t;
        const float currentLen = m_length * t;

        const Vector2 pt = {
            m_anchorPos.x + std::sin(currentAngle) * currentLen,
            m_anchorPos.y + std::cos(currentAngle) * currentLen
        };

        DrawLineEx(prevPt, pt, 5.5f, Color{ 28, 92, 42, 255 });
        DrawLineEx(prevPt, pt, 2.5f, Color{ 78, 185, 86, 255 });

        if (i % 3 == 0) {
            const float leafDir = (i % 2 == 0) ? 1.0f : -1.0f;
            const Vector2 leafPt = { pt.x + leafDir * 7.0f, pt.y - 2.0f };
            DrawEllipse(static_cast<int>(leafPt.x), static_cast<int>(leafPt.y), 5.0f, 3.0f, Color{ 118, 215, 90, 235 });
        }

        prevPt = pt;
    }

    // 3. Soft glow & grab knot handle
    const Color tipGlow = m_isAttached
        ? Color{ 0, 255, 200, 255 }
        : (m_isGrabCandidate ? Color{ 200, 255, 120, 255 } : Color{ 120, 240, 90, 255 });
    DrawGlowCircle(tip, 20.0f, Fade(tipGlow, 0.25f), BLANK);
    DrawCircleV(tip, 8.5f, Color{ 22, 72, 32, 255 });
    DrawCircleV(tip, 5.2f, tipGlow);

    // Grab-range ring affordance when approaching vine
    if (!m_isAttached && m_isGrabCandidate) {
        const float pulseR = 16.0f + std::sin(m_idleTimer * 10.0f) * 3.0f;
        DrawCircleLines(static_cast<int>(tip.x), static_cast<int>(tip.y), pulseR, Color{ 140, 255, 130, 220 });
    }

    // Sweet-spot upswing release indicator
    if (m_isAttached && std::abs(m_angularVelocity * m_length) > 310.0f) {
        const float linearSpeed = m_angularVelocity * m_length;
        if (-std::sin(m_angle) * linearSpeed < -45.0f) {
            DrawCircleLines(static_cast<int>(tip.x), static_cast<int>(tip.y), 18.0f, Color{ 255, 215, 0, 210 });
            DrawCircleLines(static_cast<int>(tip.x), static_cast<int>(tip.y), 24.0f, Color{ 255, 255, 120, 140 });
        }
    }
}

void Vine::DrawDebug() const {
    const Vector2 tip = GetTipPosition();
    DrawCircleLines(static_cast<int>(tip.x), static_cast<int>(tip.y), 52.0f, RED);
    DrawText(TextFormat("Omega: %.2f", m_angularVelocity), static_cast<int>(tip.x + 10), static_cast<int>(tip.y), 10, YELLOW);
}
