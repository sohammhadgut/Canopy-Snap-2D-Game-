#include "Platform.h"
#include "ResourceManager.h"
#include <algorithm>
#include <cmath>

Platform::Platform(Vector2 position, Vector2 size, PlatformType type)
    : Entity(position, size, EntityType::PLATFORM),
      m_platformType(type),
      m_startPos(position),
      m_endPos(position),
      m_speed(0.0f),
      m_movingToEnd(true),
      m_platformVelocity({ 0.0f, 0.0f }),
      m_revealOnApproach(false),
      m_revealed(false),
      m_visibilityTimer(0.0f),
      m_maxVisibilityTime(2.0f),
      m_slippery(false) {}

Platform::Platform(Vector2 startPos, Vector2 endPos, Vector2 size, float speed)
    : Entity(startPos, size, EntityType::PLATFORM),
      m_platformType(PlatformType::MOVING),
      m_startPos(startPos),
      m_endPos(endPos),
      m_speed(speed),
      m_movingToEnd(true),
      m_platformVelocity({ 0.0f, 0.0f }),
      m_revealOnApproach(false),
      m_revealed(false),
      m_visibilityTimer(0.0f),
      m_maxVisibilityTime(2.0f),
      m_slippery(false) {}

void Platform::Reset() {
    m_position = m_startPos;
    m_movingToEnd = true;
    m_platformVelocity = { 0.0f, 0.0f };
    if (m_revealOnApproach) {
        m_revealed = false;
        m_visibilityTimer = 0.0f;
        m_active = false;
    } else {
        m_active = true;
    }
}

void Platform::SetRevealOnApproach() {
    m_revealOnApproach = true;
    m_revealed = false;
    m_visibilityTimer = 0.0f;
    m_active = false;
}

void Platform::RevealFor(float seconds) {
    if (!CanBeRevealed()) return;
    m_revealed = true;
    m_maxVisibilityTime = seconds;
    m_visibilityTimer = seconds;
    Activate();
}

void Platform::Update(float dt) {
    if (m_revealed && m_visibilityTimer > 0.0f) {
        m_visibilityTimer -= dt;
        if (m_visibilityTimer <= 0.0f) {
            m_visibilityTimer = 0.0f;
            Destroy();
        }
    }
    if (m_platformType != PlatformType::MOVING) return;

    const Vector2 target = m_movingToEnd ? m_endPos : m_startPos;
    const Vector2 dir = Vector2Subtract(target, m_position);
    const float dist = Vector2Length(dir);
    const float moveStep = m_speed * dt;

    if (dist <= moveStep) {
        m_position = target;
        m_movingToEnd = !m_movingToEnd;
        const Vector2 nextTarget = m_movingToEnd ? m_endPos : m_startPos;
        const Vector2 nextDir = Vector2Normalize(Vector2Subtract(nextTarget, m_position));
        m_platformVelocity = Vector2Scale(nextDir, m_speed);
    } else {
        const Vector2 normDir = Vector2Normalize(dir);
        m_platformVelocity = Vector2Scale(normDir, m_speed);
        m_position = Vector2Add(m_position, Vector2Scale(normDir, moveStep));
    }
}

void Platform::Draw() {
    const Rectangle bounds = GetBounds();

    if (m_platformType == PlatformType::ONE_WAY) {
        float alpha = 1.0f;
        if (m_revealOnApproach && m_revealed && m_maxVisibilityTime > 0.0f) {
            alpha = std::clamp(m_visibilityTimer / m_maxVisibilityTime, 0.0f, 1.0f);
            // Slight warning flicker during final 0.6s
            if (m_visibilityTimer < 0.6f) {
                alpha *= 0.65f + 0.35f * std::sin(GetTime() * 34.0f);
            }
        }

        const Color fill = m_revealOnApproach
            ? Fade(Color{ 130, 175, 255, 235 }, alpha)
            : Color{ 214, 126, 38, 225 };
        const Color border = m_revealOnApproach
            ? Fade(Color{ 200, 230, 255, 255 }, alpha)
            : Color{ 135, 68, 16, 255 };
        const Color topEdge = m_revealOnApproach
            ? Fade(Color{ 230, 245, 255, 255 }, alpha)
            : Color{ 255, 215, 95, 255 };

        DrawRectangleRounded(bounds, 0.25f, 4, fill);
        DrawRectangleRoundedLinesEx(bounds, 0.25f, 4, 1.5f, border);
        DrawLineEx({ bounds.x + 3.0f, bounds.y + 1.5f }, { bounds.x + bounds.width - 3.0f, bounds.y + 1.5f }, 3.0f, topEdge);

        // Countdown bar for disappearing phantom platforms
        if (m_revealOnApproach && m_revealed && m_maxVisibilityTime > 0.0f) {
            const float ratio = std::clamp(m_visibilityTimer / m_maxVisibilityTime, 0.0f, 1.0f);
            DrawRectangleRec({ bounds.x + 4.0f, bounds.y + bounds.height - 5.0f, (bounds.width - 8.0f) * ratio, 3.0f },
                             Color{ 255, 255, 255, 230 });
        }
    } else if (m_platformType == PlatformType::MOVING) {
        DrawRectangleRounded(bounds, 0.25f, 4, Color{ 26, 188, 156, 240 });
        DrawRectangleRoundedLinesEx(bounds, 0.25f, 4, 2.0f, Color{ 15, 118, 100, 255 });
        DrawCircleV({ bounds.x + bounds.width * 0.5f, bounds.y + bounds.height * 0.5f }, 3.5f, WHITE);
    } else if (m_platformType == PlatformType::TREE_BARK) {
        const Color baseColor = m_slippery ? Color{ 44, 34, 28, 255 } : Color{ 88, 50, 24, 255 };
        const Color borderColor = m_slippery ? Color{ 120, 95, 145, 255 } : Color{ 56, 30, 12, 255 };
        DrawRectangleRec(bounds, baseColor);
        DrawRectangleLinesEx(bounds, 2.0f, borderColor);

        for (float x = bounds.x + 8.0f; x < bounds.x + bounds.width - 4.0f; x += 14.0f) {
            DrawLineEx({ x, bounds.y }, { x, bounds.y + bounds.height }, 1.5f,
                       m_slippery ? Color{ 24, 18, 26, 230 } : Color{ 55, 28, 12, 230 });
        }

        if (m_slippery) {
            // Glossy oil sheen streaks so slick bark is immediately readable
            for (float y = bounds.y + 18.0f; y < bounds.y + bounds.height - 20.0f; y += 52.0f) {
                DrawLineEx({ bounds.x + 6.0f, y }, { bounds.x + 6.0f, y + 24.0f }, 3.0f, Color{ 170, 120, 220, 160 });
                DrawLineEx({ bounds.x + bounds.width - 6.0f, y + 18.0f }, { bounds.x + bounds.width - 6.0f, y + 40.0f }, 3.0f, Color{ 170, 120, 220, 160 });
            }
        } else {
            for (float y = bounds.y + 20.0f; y < bounds.y + bounds.height - 10.0f; y += 45.0f) {
                DrawRectangle(static_cast<int>(bounds.x + 2), static_cast<int>(y), 8, 14, Color{ 46, 125, 50, 220 });
                DrawRectangle(static_cast<int>(bounds.x + bounds.width - 10), static_cast<int>(y + 15), 8, 12, Color{ 46, 125, 50, 220 });
            }
        }
    } else {
        Texture2D& moss = ResourceManager::GetInstance().GetTexture("moss_platform");
        DrawRectangleRec(bounds, Color{ 76, 48, 29, 255 });
        DrawRectangle(static_cast<int>(bounds.x), static_cast<int>(bounds.y + 14.0f),
                      static_cast<int>(bounds.width), static_cast<int>(std::max(0.0f, bounds.height - 14.0f)),
                      Color{ 58, 36, 22, 180 });
        if (moss.id != 0) {
            const Rectangle source = { 0.0f, 0.0f, static_cast<float>(moss.width), static_cast<float>(moss.height) };
            const float tileWidth = std::min(180.0f, bounds.width);
            const float tileHeight = std::min(46.0f, std::max(26.0f, bounds.height));
            for (float x = bounds.x; x < bounds.x + bounds.width; x += tileWidth) {
                const float drawW = std::min(tileWidth, bounds.x + bounds.width - x);
                const float srcW = static_cast<float>(moss.width) * (drawW / tileWidth);
                const Rectangle srcClip = { 0.0f, 0.0f, srcW, source.height };
                const Rectangle destination = { x, bounds.y - 2.0f, drawW, tileHeight };
                DrawTexturePro(moss, srcClip, destination, { 0.0f, 0.0f }, 0.0f, WHITE);
            }
        } else {
            DrawRectangleLinesEx(bounds, 2.0f, Color{ 42, 28, 18, 255 });
            DrawLineEx({ bounds.x, bounds.y }, { bounds.x + bounds.width, bounds.y }, 3.5f, Color{ 46, 204, 113, 255 });
        }
    }
}

void Platform::DrawDebug() const {
    Entity::DrawDebug();
    if (m_platformType == PlatformType::MOVING) {
        DrawLineV(
            { m_startPos.x + m_size.x * 0.5f, m_startPos.y + m_size.y * 0.5f },
            { m_endPos.x + m_size.x * 0.5f, m_endPos.y + m_size.y * 0.5f },
            Fade(YELLOW, 0.6f)
        );
    }
}
