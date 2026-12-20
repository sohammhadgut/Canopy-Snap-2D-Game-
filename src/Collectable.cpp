#include "Collectable.h"
#include "ResourceManager.h"
#include <cmath>

Collectable::Collectable(Vector2 position, int scoreValue)
    : Entity(position, { 22.0f, 26.0f }, EntityType::COLLECTABLE),
      m_scoreValue(scoreValue),
      m_collected(false),
      m_baseY(position.y),
      m_bobTimer(position.x * 0.017f) {}

void Collectable::Reset() {
    m_collected = false;
    m_position.y = m_baseY;
    Activate();
}

void Collectable::Update(float dt) {
    if (!m_active) return;

    m_bobTimer += dt * 3.2f;
    m_position.y = m_baseY + std::sin(m_bobTimer) * 4.5f;
}

void Collectable::Draw() {
    if (!m_active) return;
    Texture2D& gem = ResourceManager::GetInstance().GetTexture("collectable_gem");
    if (gem.id == 0) return;

    const Vector2 center = { m_position.x + m_size.x * 0.5f, m_position.y + m_size.y * 0.5f };
    const float glowPulse = 22.0f + std::sin(m_bobTimer * 1.5f) * 4.0f;
    DrawGlowCircle(center, glowPulse, Color{ 255, 220, 70, 75 }, BLANK);

    const Rectangle source = { 0.0f, 0.0f, static_cast<float>(gem.width), static_cast<float>(gem.height) };
    const Rectangle destination = {
        center.x - 13.0f,
        center.y - 18.0f,
        26.0f,
        36.0f
    };
    DrawTexturePro(gem, source, destination, { 0.0f, 0.0f }, 0.0f, WHITE);
}

void Collectable::DrawDebug() const {
    if (!m_active) return;
    Entity::DrawDebug();
}
