#include "Player.h"
#include "ResourceManager.h"
#include "Vine.h"
#include "AnchorNode.h"
#include "ParticleSystem.h"
#include <algorithm>
#include <cmath>

Player::Player(Vector2 position)
    : Entity(position, { 26.0f, 32.0f }, EntityType::PLAYER),
      m_state(PlayerMovementState::AIRBORNE),
      m_moveSpeed(290.0f),
      m_acceleration(1650.0f),
      m_deceleration(1450.0f),
      m_airControl(0.88f),
      m_jumpForce(-450.0f),
      m_currentVine(nullptr),
      m_vineGrabCooldown(0.0f),
      m_tailNode(nullptr),
      m_targetAnchorNode(nullptr),
      m_tailAngle(0.0f),
      m_tailAngularVelocity(0.0f),
      m_tailRadius(80.0f),
      m_tailTimer(0.0f),
      m_tailMaxDuration(0.22f),
      m_tailSnapGraceTimer(0.0f),
      m_pounceMeter(30.0f),
      m_pounceTimer(0.0f),
      m_pounceDirection({ 1.0f, 0.0f }),
      m_coyoteTime(0.12f),
      m_coyoteTimer(0.0f),
      m_jumpBufferTime(0.12f),
      m_jumpBufferTimer(0.0f),
      m_facingRight(true),
      m_sweetSpotFeedbackTimer(0.0f),
      m_fragileFeedbackTimer(0.0f),
      m_squashX(1.0f),
      m_squashY(1.0f),
      m_currentAnim(nullptr) {

    Texture2D& playerTex = ResourceManager::GetInstance().GetTexture("player");

    m_animIdle      = Animation(&playerTex, 5,  7.0f, 0, 0, 128, 192, true);
    m_animRun       = Animation(&playerTex, 7, 12.0f, 0, 1, 128, 192, true);
    m_animJump      = Animation(&playerTex, 7, 10.0f, 0, 2, 128, 192, false);
    m_animSwing     = Animation(&playerTex, 7, 12.0f, 0, 3, 128, 192, true);
    m_animTailHook  = Animation(&playerTex, 7, 14.0f, 0, 4, 128, 192, true);
    m_animWallCling = Animation(&playerTex, 6,  8.0f, 0, 5, 128, 192, true);

    m_currentAnim = &m_animIdle;
}

void Player::ApplySquash(float sx, float sy) {
    m_squashX = sx;
    m_squashY = sy;
}

void Player::Reset(Vector2 spawnPos) {
    if (m_currentVine) {
        m_currentVine->DetachPlayer();
        m_currentVine = nullptr;
    }
    m_position = spawnPos;
    m_velocity = { 0.0f, 0.0f };
    m_state = PlayerMovementState::AIRBORNE;
    m_pounceTimer = 0.0f;
    m_pounceMeter = 30.0f;
    m_vineGrabCooldown = 0.0f;
    m_tailNode = nullptr;
    m_targetAnchorNode = nullptr;
    m_tailSnapGraceTimer = 0.0f;
    m_coyoteTimer = 0.0f;
    m_jumpBufferTimer = 0.0f;
    m_sweetSpotFeedbackTimer = 0.0f;
    m_fragileFeedbackTimer = 0.0f;
    m_squashX = 1.0f;
    m_squashY = 1.0f;
    m_isGrounded = false;
    m_wasGrounded = false;
    m_facingRight = true;
}

void Player::CancelPounce() {
    if (m_state == PlayerMovementState::POUNCING) {
        m_pounceTimer = 0.0f;
        m_state = PlayerMovementState::AIRBORNE;
    }
}

float Player::GetSpeed() const {
    return Vector2Length(m_velocity);
}

bool Player::TryGrabVine(const std::vector<Vine*>& vines) {
    if (m_vineGrabCooldown > 0.0f) return false;

    const Vector2 center = { m_position.x + m_size.x * 0.5f, m_position.y + m_size.y * 0.5f };

    for (auto* vine : vines) {
        if (!vine || !vine->IsActive()) continue;

        if (vine->CanGrab(center, 52.0f)) {
            m_currentVine = vine;
            m_currentVine->AttachPlayer(m_velocity);
            m_state = PlayerMovementState::BRACHIATING;
            ApplySquash(0.86f, 1.16f);
            ParticleSystem::GetInstance().EmitBurst(center, 10, Color{ 46, 204, 113, 255 }, 60.0f, 180.0f, 0.25f);
            return true;
        }
    }
    return false;
}

void Player::ReleaseVine() {
    if (!m_currentVine) return;

    bool sweetSpot = false;
    m_velocity = m_currentVine->CalculateReleaseVelocity(&sweetSpot);
    m_currentVine->DetachPlayer();
    m_currentVine = nullptr;
    m_vineGrabCooldown = 0.18f;
    m_state = PlayerMovementState::AIRBORNE;

    const Vector2 center = { m_position.x + m_size.x * 0.5f, m_position.y + m_size.y * 0.5f };
    if (sweetSpot) {
        m_sweetSpotFeedbackTimer = 0.55f;
        m_pounceMeter = std::min(100.0f, m_pounceMeter + 25.0f);
        ApplySquash(0.80f, 1.24f);
        ParticleSystem::GetInstance().EmitBurst(center, 22, Color{ 255, 215, 0, 255 }, 120.0f, 340.0f, 0.4f);
    } else {
        ApplySquash(0.90f, 1.12f);
        ParticleSystem::GetInstance().EmitBurst(center, 8, Color{ 200, 240, 200, 200 }, 60.0f, 180.0f, 0.2f);
    }
}

bool Player::TryTailSnap(const std::vector<AnchorNode*>& anchorNodes) {
    const Vector2 center = { m_position.x + m_size.x * 0.5f, m_position.y + m_size.y * 0.5f };

    AnchorNode* bestNode = nullptr;
    float bestDistSq = 1e9f;

    for (auto* node : anchorNodes) {
        if (!node || !node->IsActive() || !node->CanSnap()) continue;

        if (node->IsInRange(center)) {
            const float dx = center.x - node->GetCenter().x;
            const float dy = center.y - node->GetCenter().y;
            const float distSq = dx * dx + dy * dy;
            if (distSq < bestDistSq) {
                bestDistSq = distSq;
                bestNode = node;
            }
        }
    }

    if (!bestNode) return false;

    if (m_currentVine) {
        m_currentVine->DetachPlayer();
        m_currentVine = nullptr;
        m_vineGrabCooldown = 0.14f;
    }

    m_tailNode = bestNode;
    const bool isFragile = m_tailNode->IsFragile();
    m_tailNode->TriggerSnap();

    const Vector2 nodePos = m_tailNode->GetCenter();
    const Vector2 rel = Vector2Subtract(center, nodePos);
    m_tailRadius = std::clamp(Vector2Length(rel), 45.0f, 130.0f);
    m_tailAngle = std::atan2(rel.y, rel.x);

    const float speed = std::max(GetSpeed(), 520.0f);
    const float cross = rel.x * m_velocity.y - rel.y * m_velocity.x;
    const float rotDir = (cross >= 0.0f) ? 1.0f : -1.0f;

    m_tailAngularVelocity = rotDir * (speed / m_tailRadius);
    m_tailTimer = 0.0f;
    m_tailMaxDuration = 0.22f;
    if (isFragile) {
        m_tailAngularVelocity = 0.0f;
        m_tailMaxDuration = 0.03f;
        m_fragileFeedbackTimer = 0.65f;
        ApplySquash(1.25f, 0.78f);
    } else {
        ApplySquash(0.84f, 1.18f);
    }

    m_state = PlayerMovementState::TAIL_PIVOTING;
    ParticleSystem::GetInstance().EmitTailSnap(center, nodePos);
    return true;
}

void Player::ReleaseTailSnap() {
    if (!m_tailNode) return;

    const float speed = std::abs(m_tailAngularVelocity * m_tailRadius) * 1.15f;
    const float launchAngle = m_tailAngle + ((m_tailAngularVelocity > 0.0f) ? (PI * 0.5f) : (-PI * 0.5f));

    m_velocity = {
        std::cos(launchAngle) * speed,
        std::sin(launchAngle) * speed
    };

    const Vector2 center = { m_position.x + m_size.x * 0.5f, m_position.y + m_size.y * 0.5f };
    if (speed > 1.0f) {
        ParticleSystem::GetInstance().EmitBurst(center, 18, Color{ 0, 255, 230, 255 }, 120.0f, 320.0f, 0.35f);
        m_pounceMeter = std::min(100.0f, m_pounceMeter + 20.0f);
        m_tailSnapGraceTimer = 0.16f;
        ApplySquash(0.82f, 1.22f);
    }

    m_tailNode = nullptr;
    m_state = PlayerMovementState::AIRBORNE;
}

bool Player::TryPounce() {
    if (m_pounceMeter < 25.0f) return false;
    m_pounceMeter -= 25.0f;

    Vector2 dir = { 0.0f, 0.0f };
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) dir.x += 1.0f;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))  dir.x -= 1.0f;
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W))    dir.y -= 1.0f;
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S))  dir.y += 1.0f;

    if (Vector2Length(dir) < 0.1f) {
        dir = { m_facingRight ? 1.0f : -1.0f, -0.2f };
    }
    dir = Vector2Normalize(dir);

    m_pounceDirection = dir;
    m_pounceTimer = 0.24f;
    m_velocity = Vector2Scale(dir, 850.0f);

    if (m_currentVine) {
        m_currentVine->DetachPlayer();
        m_currentVine = nullptr;
        m_vineGrabCooldown = 0.18f;
    }
    if (m_tailNode) {
        m_tailNode = nullptr;
    }

    m_state = PlayerMovementState::POUNCING;
    ApplySquash(1.28f, 0.76f);

    const Vector2 center = { m_position.x + m_size.x * 0.5f, m_position.y + m_size.y * 0.5f };
    ParticleSystem::GetInstance().EmitBurst(center, 24, Color{ 255, 140, 0, 255 }, 150.0f, 400.0f, 0.4f);
    return true;
}

void Player::HandleInput(float dt, const std::vector<Vine*>& vines, const std::vector<AnchorNode*>& anchorNodes) {
    const Vector2 center = { m_position.x + m_size.x * 0.5f, m_position.y + m_size.y * 0.5f };

    // Update nearest anchor highlight
    m_targetAnchorNode = nullptr;
    float bestDistSq = 1e9f;
    for (auto* node : anchorNodes) {
        if (!node || !node->IsActive()) continue;
        node->SetHighlighted(false);
        if (node->IsInRange(center) && node->CanSnap()) {
            const float dx = center.x - node->GetCenter().x;
            const float dy = center.y - node->GetCenter().y;
            const float dsq = dx * dx + dy * dy;
            if (dsq < bestDistSq) {
                bestDistSq = dsq;
                m_targetAnchorNode = node;
            }
        }
    }
    if (m_targetAnchorNode) {
        m_targetAnchorNode->SetHighlighted(true);
    }

    // Update vine grab candidate ring for visual affordance
    for (auto* vine : vines) {
        if (!vine || !vine->IsActive()) continue;
        vine->SetGrabCandidate(m_state != PlayerMovementState::BRACHIATING &&
                               m_vineGrabCooldown <= 0.0f &&
                               vine->CanGrab(center, 52.0f));
    }

    // 1. BRACHIATING STATE
    if (m_state == PlayerMovementState::BRACHIATING) {
        float pumpInput = 0.0f;
        if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) pumpInput += 1.0f;
        if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))  pumpInput -= 1.0f;

        if (pumpInput > 0.0f) m_facingRight = true;
        else if (pumpInput < 0.0f) m_facingRight = false;

        if (m_currentVine) {
            m_currentVine->ApplyPumpTorque(pumpInput, dt);
        }

        // Only detach when neither swing hold input is held
        if (!IsKeyDown(KEY_SPACE) && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            ReleaseVine();
            return;
        }

        if (IsKeyPressed(KEY_E) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_LEFT_SHIFT)) {
            TryTailSnap(anchorNodes);
            return;
        }

        if (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_F) || IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) {
            TryPounce();
        }
        return;
    }

    // 2. TAIL PIVOTING STATE
    if (m_state == PlayerMovementState::TAIL_PIVOTING) {
        m_tailTimer += dt;
        m_tailAngle += m_tailAngularVelocity * dt;

        ParticleSystem::GetInstance().EmitTrail(center, m_velocity, Color{ 0, 255, 230, 220 }, 5.0f, 0.2f);

        if (m_tailTimer >= m_tailMaxDuration ||
            IsKeyReleased(KEY_E) ||
            IsMouseButtonReleased(MOUSE_BUTTON_RIGHT) ||
            IsKeyReleased(KEY_LEFT_SHIFT)) {
            ReleaseTailSnap();
        }
        return;
    }

    // 3. POUNCING STATE
    if (m_state == PlayerMovementState::POUNCING) {
        m_pounceTimer -= dt;
        m_velocity = Vector2Scale(m_pounceDirection, 850.0f);

        ParticleSystem::GetInstance().EmitTrail(center, m_velocity, Color{ 255, 140, 0, 240 }, 6.0f, 0.25f);

        if (m_pounceTimer <= 0.0f) {
            m_state = PlayerMovementState::AIRBORNE;
        }
        return;
    }

    // 4. AIRBORNE / WALL_SLIDING INPUTS
    const bool jumpPressed = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
    if (jumpPressed) {
        m_jumpBufferTimer = m_jumpBufferTime;
    } else {
        m_jumpBufferTimer = std::max(0.0f, m_jumpBufferTimer - dt);
    }

    if (m_isGrounded) {
        m_coyoteTimer = m_coyoteTime;
    } else {
        m_coyoteTimer = std::max(0.0f, m_coyoteTimer - dt);
    }

    float moveInput = 0.0f;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) moveInput += 1.0f;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))  moveInput -= 1.0f;

    if (moveInput > 0.0f) m_facingRight = true;
    else if (moveInput < 0.0f) m_facingRight = false;

    // Wall cling & buffered wall jump
    if (!m_isGrounded && (m_isWallLeft || m_isWallRight)) {
        m_state = PlayerMovementState::WALL_SLIDING;
        if (m_velocity.y > 65.0f) {
            m_velocity.y = 65.0f;
        }

        if (m_jumpBufferTimer > 0.0f) {
            const float wallDir = m_isWallLeft ? 1.0f : -1.0f;
            m_velocity.x = wallDir * 380.0f;
            m_velocity.y = m_jumpForce * 0.96f;
            m_facingRight = (wallDir > 0.0f);
            m_state = PlayerMovementState::AIRBORNE;
            m_jumpBufferTimer = 0.0f;
            m_coyoteTimer = 0.0f;
            ApplySquash(0.82f, 1.22f);
            ParticleSystem::GetInstance().EmitBurst(center, 12, Color{ 180, 130, 80, 255 }, 80.0f, 220.0f, 0.3f);
        }
    } else if (m_state == PlayerMovementState::WALL_SLIDING) {
        m_state = PlayerMovementState::AIRBORNE;
    }

    // Ground / coyote jump
    if (m_jumpBufferTimer > 0.0f && (m_isGrounded || m_coyoteTimer > 0.0f)) {
        m_velocity.y = m_jumpForce;
        m_isGrounded = false;
        m_coyoteTimer = 0.0f;
        m_jumpBufferTimer = 0.0f;
        m_state = PlayerMovementState::AIRBORNE;
        ApplySquash(0.80f, 1.24f);
        ParticleSystem::GetInstance().EmitBurst(
            { center.x, m_position.y + m_size.y }, 10, Color{ 195, 225, 200, 215 }, 50.0f, 145.0f, 0.25f);
    }

    // Horizontal acceleration & friction
    const float currentAccel = m_isGrounded ? m_acceleration : (m_acceleration * m_airControl);
    const float currentDecel = m_isGrounded ? m_deceleration : (m_deceleration * m_airControl);

    if (moveInput != 0.0f) {
        const float targetSpeed = moveInput * m_moveSpeed;
        if (m_velocity.x < targetSpeed) {
            m_velocity.x = std::min(m_velocity.x + currentAccel * dt, targetSpeed);
        } else if (m_velocity.x > targetSpeed) {
            m_velocity.x = std::max(m_velocity.x - currentAccel * dt, targetSpeed);
        }
    } else {
        if (m_velocity.x > 0.0f) {
            m_velocity.x = std::max(0.0f, m_velocity.x - currentDecel * dt);
        } else if (m_velocity.x < 0.0f) {
            m_velocity.x = std::min(0.0f, m_velocity.x + currentDecel * dt);
        }
    }

    // Grab vine when holding Space (after jump press frame) or Left Mouse Button
    if ((IsKeyDown(KEY_SPACE) && !jumpPressed) || IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        TryGrabVine(vines);
    }

    if (IsKeyPressed(KEY_E) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_LEFT_SHIFT)) {
        TryTailSnap(anchorNodes);
    }

    if (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_F) || IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) {
        TryPounce();
    }
}

void Player::Update(float dt) {
    m_sweetSpotFeedbackTimer = std::max(0.0f, m_sweetSpotFeedbackTimer - dt);
    m_fragileFeedbackTimer = std::max(0.0f, m_fragileFeedbackTimer - dt);
    m_vineGrabCooldown = std::max(0.0f, m_vineGrabCooldown - dt);
    m_tailSnapGraceTimer = std::max(0.0f, m_tailSnapGraceTimer - dt);

    // Smooth squash & stretch recovery
    const float recover = ExpLerpFactor(14.0f, dt);
    m_squashX += (1.0f - m_squashX) * recover;
    m_squashY += (1.0f - m_squashY) * recover;

    // Landing impact puff & squash
    if (m_isGrounded && !m_wasGrounded) {
        ApplySquash(1.22f, 0.80f);
        ParticleSystem::GetInstance().EmitBurst(
            { m_position.x + m_size.x * 0.5f, m_position.y + m_size.y },
            8, Color{ 190, 210, 175, 190 }, 35.0f, 110.0f, 0.22f
        );
    }

    // 1. BRACHIATING
    if (m_state == PlayerMovementState::BRACHIATING && m_currentVine) {
        const Vector2 tip = m_currentVine->GetTipPosition();
        m_position = { tip.x - m_size.x * 0.5f, tip.y };
        const float vTangent = m_currentVine->GetAngularVelocity() * m_currentVine->GetLength();
        m_velocity = {
            std::cos(m_currentVine->GetAngle()) * vTangent,
            -std::sin(m_currentVine->GetAngle()) * vTangent
        };

        if (std::abs(vTangent) > 350.0f) {
            m_pounceMeter = std::min(100.0f, m_pounceMeter + dt * 35.0f);
        }
    }
    // 2. TAIL PIVOTING
    else if (m_state == PlayerMovementState::TAIL_PIVOTING && m_tailNode) {
        const Vector2 nPos = m_tailNode->GetCenter();
        m_position = {
            nPos.x + std::cos(m_tailAngle) * m_tailRadius - m_size.x * 0.5f,
            nPos.y + std::sin(m_tailAngle) * m_tailRadius - m_size.y * 0.5f
        };
        const float speed = std::abs(m_tailAngularVelocity * m_tailRadius);
        const float tangAngle = m_tailAngle + ((m_tailAngularVelocity > 0.0f) ? (PI * 0.5f) : (-PI * 0.5f));
        m_velocity = { std::cos(tangAngle) * speed, std::sin(tangAngle) * speed };
    }
    // 3. AIRBORNE / POUNCING
    else {
        if (GetSpeed() > 420.0f) {
            m_pounceMeter = std::min(100.0f, m_pounceMeter + dt * 25.0f);
            const Vector2 curCenter = { m_position.x + m_size.x * 0.5f, m_position.y + m_size.y * 0.5f };
            ParticleSystem::GetInstance().EmitTrail(curCenter, m_velocity, Color{ 0, 200, 255, 180 }, 4.0f, 0.2f);
        }
    }

    UpdateAnimations(dt);
}

void Player::UpdateAnimations(float dt) {
    if (m_state == PlayerMovementState::BRACHIATING) {
        m_currentAnim = &m_animSwing;
        if (m_currentVine) {
            const float angle = m_currentVine->GetAngle();
            const float norm = (angle + 1.2f) / 2.4f;
            m_animSwing.SetCurrentFrame(std::clamp(static_cast<int>(norm * 7.0f), 0, 6));
        } else {
            m_animSwing.Update(dt);
        }
    } else if (m_state == PlayerMovementState::TAIL_PIVOTING) {
        m_currentAnim = &m_animTailHook;
        m_animTailHook.Update(dt);
    } else if (m_state == PlayerMovementState::WALL_SLIDING) {
        m_currentAnim = &m_animWallCling;
        m_animWallCling.Update(dt);
    } else if (m_state == PlayerMovementState::POUNCING) {
        m_currentAnim = &m_animJump;
        m_animJump.SetCurrentFrame(3);
    } else if (!m_isGrounded) {
        m_currentAnim = &m_animJump;
        if (m_velocity.y < -180.0f) {
            m_animJump.SetCurrentFrame(1);
        } else if (m_velocity.y < 80.0f) {
            m_animJump.SetCurrentFrame(3);
        } else {
            m_animJump.SetCurrentFrame(5);
        }
    } else {
        if (std::abs(m_velocity.x) > 15.0f) {
            m_currentAnim = &m_animRun;
            m_animRun.SetFrameSpeed(std::clamp(std::abs(m_velocity.x) * 0.05f, 6.0f, 18.0f));
            m_animRun.Update(dt);
        } else {
            m_currentAnim = &m_animIdle;
            m_animIdle.Update(dt);
        }
    }
}

void Player::Draw() {
    const Vector2 center = { m_position.x + m_size.x * 0.5f, m_position.y + m_size.y * 0.5f };
    constexpr float scale = 0.42f;
    const float spriteW = 128.0f * scale * m_squashX;
    const float spriteH = 192.0f * scale * m_squashY;

    // Preview dotted tether toward in-range tail-snap anchor
    if (m_targetAnchorNode && m_state != PlayerMovementState::TAIL_PIVOTING) {
        const Vector2 target = m_targetAnchorNode->GetCenter();
        constexpr int dots = 8;
        const Color dotCol = m_targetAnchorNode->IsFragile()
            ? Color{ 255, 165, 110, 120 }
            : Color{ 0, 255, 230, 120 };
        for (int i = 1; i < dots; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(dots);
            const Vector2 pt = Vector2Lerp(center, target, t);
            DrawCircleV(pt, 2.0f, dotCol);
        }
    }

    // Active tail-snap cyan tether whip
    if (m_state == PlayerMovementState::TAIL_PIVOTING && m_tailNode) {
        const Vector2 hipPos = { m_position.x + (m_facingRight ? 4.0f : m_size.x - 4.0f), m_position.y + 16.0f };
        const Vector2 nodeCenter = m_tailNode->GetCenter();
        DrawLineEx(hipPos, nodeCenter, 5.0f, Color{ 0, 255, 230, 140 });
        DrawLineEx(hipPos, nodeCenter, 2.5f, WHITE);
    }

    float drawX = center.x - spriteW * 0.5f;
    float drawY = (m_position.y + m_size.y) - spriteH * (175.0f / 192.0f);
    bool flipX = !m_facingRight;

    if (m_state == PlayerMovementState::BRACHIATING && m_currentVine) {
        const Vector2 vineTip = m_currentVine->GetTipPosition();
        drawX = vineTip.x - spriteW * 0.5f;
        drawY = vineTip.y - (14.0f * scale * m_squashY);
        flipX = (m_currentVine->GetAngularVelocity() < 0.0f);
    } else if (m_state == PlayerMovementState::WALL_SLIDING) {
        flipX = m_isWallLeft;
    }

    Color tint = WHITE;
    if (m_state == PlayerMovementState::POUNCING) {
        tint = Color{ 255, 165, 55, 255 };
    } else if (GetSpeed() > 500.0f) {
        tint = Color{ 210, 248, 255, 255 };
    }

    if (m_currentAnim) {
        m_currentAnim->Draw({ drawX, drawY }, { spriteW, spriteH }, flipX, tint);
    }

    if (m_sweetSpotFeedbackTimer > 0.0f) {
        const char* txt = "PERFECT SNAP!";
        const int tw = MeasureText(txt, 11);
        DrawText(txt, static_cast<int>(center.x - tw * 0.5f),
                 static_cast<int>(m_position.y - 24 - (0.55f - m_sweetSpotFeedbackTimer) * 18.0f),
                 11, Fade(Color{ 255, 215, 0, 255 }, std::min(1.0f, m_sweetSpotFeedbackTimer * 2.5f)));
    }
    if (m_fragileFeedbackTimer > 0.0f) {
        const char* txt = "FAKE ANCHOR!";
        const int tw = MeasureText(txt, 11);
        DrawText(txt, static_cast<int>(center.x - tw * 0.5f),
                 static_cast<int>(m_position.y - 28 - (0.65f - m_fragileFeedbackTimer) * 14.0f),
                 11, Fade(Color{ 255, 95, 85, 255 }, std::min(1.0f, m_fragileFeedbackTimer * 2.5f)));
    }
}

void Player::DrawDebug() const {
    DrawRectangleLinesEx(GetBounds(), 1.0f, GREEN);
    DrawText(TextFormat("Spd: %.0f", GetSpeed()), static_cast<int>(m_position.x), static_cast<int>(m_position.y - 12), 10, WHITE);
}
