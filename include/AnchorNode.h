#pragma once

#include "Entity.h"

enum class AnchorType {
    GLOWING_MUSHROOM,
    STURDY_BRANCH_KNOT
};

class AnchorNode : public Entity {
public:
    AnchorNode(Vector2 position, AnchorType type = AnchorType::GLOWING_MUSHROOM, float radius = 150.0f, bool fragile = false);

    void Update(float dt) override;
    void Draw() override;
    void DrawDebug() const override;

    void Reset();

    bool IsInRange(Vector2 playerCenter) const;
    Vector2 GetCenter() const { return m_position; }
    float GetRadius() const { return m_radius; }
    AnchorType GetAnchorType() const { return m_anchorType; }
    bool IsFragile() const { return m_fragile; }
    void SetRequired(bool required) { m_required = required; }
    bool IsRequired() const { return m_required; }
    void SetMovingPath(Vector2 endPosition, float speed);

    void SetHighlighted(bool highlighted) { m_isHighlighted = highlighted; }
    bool IsHighlighted() const { return m_isHighlighted; }

    void TriggerSnap();
    bool CanSnap() const { return m_active && m_cooldownTimer <= 0.0f; }

private:
    AnchorType m_anchorType;
    float m_radius;
    bool m_isHighlighted;
    float m_cooldownTimer;
    float m_pulseTimer;
    bool m_fragile;
    bool m_required;
    Vector2 m_startPos;
    Vector2 m_endPos;
    float m_moveSpeed;
    bool m_movingToEnd;
};
