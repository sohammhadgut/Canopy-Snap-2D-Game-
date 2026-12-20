#include "AnchorNode.h"
#include "ParticleSystem.h"
#include "ResourceManager.h"
#include <cmath>

AnchorNode::AnchorNode(Vector2 position, AnchorType type, float radius, bool fragile)
    : Entity(position, { 32.0f, 32.0f }, EntityType::ANCHOR_NODE),
      m_anchorType(type),
      m_radius(radius),
      m_isHighlighted(false),
      m_cooldownTimer(0.0f),
      m_pulseTimer(0.0f),
      m_fragile(fragile),
      m_required(false),
      m_startPos(position),
      m_endPos(position),
      m_moveSpeed(0.0f),
      m_movingToEnd(true) {}

void AnchorNode::Reset() {
    m_position = m_startPos;
    m_movingToEnd = true;
    m_cooldownTimer = 0.0f;
    m_isHighlighted = false;
    Activate();
}

void AnchorNode::SetMovingPath(Vector2 endPosition, float speed) {
    m_endPos = endPosition;
    m_moveSpeed = speed;
}

bool AnchorNode::IsInRange(Vector2 playerCenter) const {
    const float dx = playerCenter.x - m_position.x;
    const float dy = playerCenter.y - m_position.y;
    return (dx * dx + dy * dy) <= (m_radius * m_radius);
}

void AnchorNode::TriggerSnap() {
    m_cooldownTimer = 0.42f;
    const Color burstCol = m_fragile ? Color{ 255, 100, 90, 255 } : Color{ 0, 255, 230, 255 };
    ParticleSystem::GetInstance().EmitBurst(m_position, m_fragile ? 20 : 14, burstCol, 80.0f, 260.0f, 0.35f);
    if (m_fragile) {
        Destroy();
    }
}

void AnchorNode::Update(float dt) {
    m_pulseTimer += dt;
    if (m_moveSpeed > 0.0f) {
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
    if (m_cooldownTimer > 0.0f) {
        m_cooldownTimer -= dt;
    }
}

void AnchorNode::Draw() {
    const float pulse = std::sin(m_pulseTimer * 4.0f) * 2.0f;
    const float baseRadius = 14.0f + pulse;

    // Distinct golden beacon for required objective anchors
    if (m_required) {
        const float ringR = 26.0f + std::sin(m_pulseTimer * 6.0f) * 6.0f;
        DrawGlowCircle(m_position, 48.0f + pulse * 3.0f, Color{ 255, 215, 0, 95 }, BLANK);
        DrawCircleLines(static_cast<int>(m_position.x), static_cast<int>(m_position.y),
                        ringR, Color{ 255, 215, 0, 220 });
    }

    if (m_anchorType == AnchorType::GLOWING_MUSHROOM) {
        Texture2D& anchor = ResourceManager::GetInstance().GetTexture("snap_anchor");
        if (anchor.id != 0) {
            const Color glowCol = m_fragile ? Color{ 255, 95, 95, 65 } : Color{ 0, 240, 220, 70 };
            DrawGlowCircle(m_position, baseRadius * 2.3f, glowCol, BLANK);
            const Rectangle source = { 0.0f, 0.0f, static_cast<float>(anchor.width), static_cast<float>(anchor.height) };
            const Rectangle destination = { m_position.x - 17.0f, m_position.y - 20.0f, 34.0f, 40.0f };
            Color tint = WHITE;
            if (m_fragile) {
                const unsigned char flicker = static_cast<unsigned char>(210 + std::sin(m_pulseTimer * 14.0f) * 40.0f);
                tint = Color{ 255, 130, 120, flicker };
            }
            DrawTexturePro(anchor, source, destination, { 0.0f, 0.0f }, 0.0f, tint);
        } else {
            DrawCircleV(m_position, baseRadius, m_fragile ? RED : SKYBLUE);
        }
    } else {
        Color knotColor = m_isHighlighted ? Color{ 241, 196, 15, 255 } : Color{ 130, 80, 40, 255 };
        if (m_fragile) {
            knotColor = Color{ 165, 72, 65, 255 };
        }
        DrawCircleV(m_position, baseRadius, knotColor);
        DrawCircleLines(static_cast<int>(m_position.x), static_cast<int>(m_position.y), baseRadius + 3.0f, Color{ 80, 45, 20, 255 });
        DrawCircleV(m_position, 4.0f, m_fragile ? Color{ 255, 140, 120, 230 } : Color{ 245, 230, 150, 220 });
    }

    // Subtle crack overlay for fragile anchors
    if (m_fragile) {
        DrawLineEx({ m_position.x - 6.0f, m_position.y - 6.0f }, { m_position.x + 2.0f, m_position.y + 1.0f }, 1.5f, Color{ 45, 12, 12, 220 });
        DrawLineEx({ m_position.x + 2.0f, m_position.y + 1.0f }, { m_position.x - 2.0f, m_position.y + 8.0f }, 1.5f, Color{ 45, 12, 12, 220 });
    }

    // Interactive snap reticle when in range
    if (m_isHighlighted && m_cooldownTimer <= 0.0f) {
        const float reticleRadius = 26.0f + std::sin(m_pulseTimer * 8.0f) * 3.0f;
        const Color reticleColor = m_fragile ? Color{ 255, 195, 110, 230 } : Color{ 0, 255, 230, 230 };
        const Color outerColor = m_fragile ? Color{ 255, 140, 90, 100 } : Color{ 0, 255, 230, 100 };

        DrawCircleLines(static_cast<int>(m_position.x), static_cast<int>(m_position.y), reticleRadius, reticleColor);
        DrawCircleLines(static_cast<int>(m_position.x), static_cast<int>(m_position.y), reticleRadius + 4.0f, outerColor);

        const float armLen = 8.0f;
        DrawLineEx({ m_position.x - reticleRadius - armLen, m_position.y }, { m_position.x - reticleRadius + 2.0f, m_position.y }, 2.0f, reticleColor);
        DrawLineEx({ m_position.x + reticleRadius - 2.0f, m_position.y }, { m_position.x + reticleRadius + armLen, m_position.y }, 2.0f, reticleColor);
        DrawLineEx({ m_position.x, m_position.y - reticleRadius - armLen }, { m_position.x, m_position.y - reticleRadius + 2.0f }, 2.0f, reticleColor);
        DrawLineEx({ m_position.x, m_position.y + reticleRadius - 2.0f }, { m_position.x, m_position.y + reticleRadius + armLen }, 2.0f, reticleColor);

        const char* prompt = m_required ? "KEY SNAP [E]" : "TAIL SNAP [E]";
        const int tw = MeasureText(prompt, 10);
        DrawText(prompt, static_cast<int>(m_position.x - tw * 0.5f), static_cast<int>(m_position.y - 40), 10, reticleColor);
    }
}

void AnchorNode::DrawDebug() const {
    DrawCircleLines(static_cast<int>(m_position.x), static_cast<int>(m_position.y), m_radius, SKYBLUE);
}
