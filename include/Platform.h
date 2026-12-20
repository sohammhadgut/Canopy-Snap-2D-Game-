#pragma once

#include "Entity.h"

class Platform : public Entity {
public:
    Platform(Vector2 position, Vector2 size, PlatformType type = PlatformType::SOLID);
    Platform(Vector2 startPos, Vector2 endPos, Vector2 size, float speed);

    void Update(float dt) override;
    void Draw() override;
    void DrawDebug() const override;

    void Reset();

    PlatformType GetPlatformType() const { return m_platformType; }
    Vector2 GetPlatformVelocity() const { return m_platformVelocity; }

    void SetRevealOnApproach();
    bool CanBeRevealed() const { return m_revealOnApproach && !m_revealed; }
    void RevealFor(float seconds);

    void SetSlippery(bool slippery) { m_slippery = slippery; }
    bool IsSlippery() const { return m_slippery; }

private:
    PlatformType m_platformType;

    // Moving platform mechanics
    Vector2 m_startPos;
    Vector2 m_endPos;
    float m_speed;
    bool m_movingToEnd;
    Vector2 m_platformVelocity;

    // Phantom (disappearing) platform mechanics
    bool m_revealOnApproach;
    bool m_revealed;
    float m_visibilityTimer;
    float m_maxVisibilityTime;

    // Slippery oiled bark (Level 3)
    bool m_slippery;
};
