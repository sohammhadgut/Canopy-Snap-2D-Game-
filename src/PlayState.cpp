#include "PlayState.h"
#include "GameStateManager.h"
#include "MenuState.h"
#include "ParticleSystem.h"
#include "ResourceManager.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
const char* kLevelNames[PlayState::LEVEL_COUNT] = {
    "High Roost Run",
    "Bramble Sprint",
    "Sanctum Gauntlet",
    "Misdirection Mire",
    "Panic Pendulum",
    "Sunk Cost Spire",
    "Phantom Branch"
};
} // namespace

PlayState::PlayState(int levelIndex)
    : m_physics(1100.0f, 950.0f),
      m_levelIndex(levelIndex),
      m_rotWave(520.0f, 8.0f, 310.0f) {
    if (m_levelIndex < 0 || m_levelIndex >= LEVEL_COUNT) {
        m_levelIndex = 0;
    }
    m_levelName = kLevelNames[m_levelIndex];
}

void PlayState::Init(GameStateManager* manager) {
    m_manager = manager;

    m_camera.rotation = 0.0f;
    m_camera.zoom = 1.0f;
    m_camera.offset = { GetScreenWidth() * 0.42f, GetScreenHeight() * 0.54f };

    BuildCanopyCourse();
    UpdateCamera(0.0f, true);
}

void PlayState::Cleanup() {
    m_entities.clear();
    m_platforms.clear();
    m_vines.clear();
    m_anchorNodes.clear();
    m_barriers.clear();
    m_hazards.clear();
    m_collectables.clear();
    m_player = nullptr;
    m_requiredSnapAnchor = nullptr;
    ParticleSystem::GetInstance().Clear();
}

void PlayState::AddScreenShake(float amount) {
    m_screenShake = std::max(m_screenShake, amount);
}

void PlayState::ResetRun(bool fullReset) {
    if (m_player) {
        m_player->Reset(m_spawnPos);
    }

    m_rotWave.Configure(m_rotStartY, m_rotRiseSpeed, m_rotMaxRiseY, m_rotCreepSpeedX);
    m_requiredSnapCompleted = false;
    m_hitStopTimer = 0.0f;
    m_screenShake = 0.0f;

    // Always restore dynamic/destructible level elements so levels remain completable after death
    for (auto* plat : m_platforms) {
        if (plat) plat->Reset();
    }
    for (auto* vine : m_vines) {
        if (vine) vine->Reset();
    }
    for (auto* node : m_anchorNodes) {
        if (node) node->Reset();
    }
    for (auto* h : m_hazards) {
        if (h) h->Reset();
    }

    if (fullReset) {
        m_score = 0;
        m_runTimer = 0.0f;
        m_reachedSanctuary = false;
        for (auto* b : m_barriers) {
            if (b) b->Reset();
        }
        for (auto* item : m_collectables) {
            if (item) item->Reset();
        }
    }

    UpdateCamera(0.0f, true);
}

void PlayState::BuildCanopyCourse() {
    Cleanup();

    m_spawnPos = { 80.0f, 260.0f };
    m_runTimer = 0.0f;
    m_score = 0;
    m_reachedSanctuary = false;
    m_requiredSnapCompleted = false;
    m_hitStopTimer = 0.0f;

    // Configure RotWave limits per level type so horizontal sanctuaries at y=210 are never flooded
    if (m_levelIndex == 5) {
        m_rotStartY = 520.0f;
        m_rotMaxRiseY = -740.0f;
        m_rotRiseSpeed = 12.0f;
        m_rotCreepSpeedX = 0.0f; // Pure vertical climb; no left wall pursuit
    } else {
        m_rotStartY = 520.0f;
        m_rotMaxRiseY = 310.0f; // Floods ground pits without submerging goal/phantom platforms
        m_rotRiseSpeed = 8.0f;
        m_rotCreepSpeedX = (m_levelIndex == 1) ? 55.0f : 40.0f;
    }
    m_rotWave.Configure(m_rotStartY, m_rotRiseSpeed, m_rotMaxRiseY, m_rotCreepSpeedX);

    // 1. Create Macaque Player
    auto player = std::make_unique<Player>(m_spawnPos);
    m_player = player.get();
    m_entities.push_back(std::move(player));

    auto addPlatform = [this](std::unique_ptr<Platform> plat) {
        Platform* ptr = plat.get();
        m_platforms.push_back(ptr);
        m_entities.push_back(std::move(plat));
        return ptr;
    };
    auto addVine = [this](std::unique_ptr<Vine> vine) {
        m_vines.push_back(vine.get());
        m_entities.push_back(std::move(vine));
    };
    auto addAnchor = [this](std::unique_ptr<AnchorNode> node) {
        AnchorNode* ptr = node.get();
        m_anchorNodes.push_back(ptr);
        m_entities.push_back(std::move(node));
        return ptr;
    };
    auto addBarrier = [this](std::unique_ptr<BreakableBarrier> b) {
        m_barriers.push_back(b.get());
        m_entities.push_back(std::move(b));
    };
    auto addHazard = [this](std::unique_ptr<Hazard> h) {
        m_hazards.push_back(h.get());
        m_entities.push_back(std::move(h));
    };
    auto addCollectable = [this](std::unique_ptr<Collectable> c) {
        m_collectables.push_back(c.get());
        m_entities.push_back(std::move(c));
    };

    // Forest floor foundation
    addPlatform(std::make_unique<Platform>(
        Vector2{ -400.0f, 490.0f }, Vector2{ 6000.0f, 700.0f }, PlatformType::SOLID));

    // Level 5: Sunk Cost Spire (vertical climb)
    if (m_levelIndex == 5) {
        m_goalSanctuary = { 1030.0f, -960.0f };
        addPlatform(std::make_unique<Platform>(Vector2{ 20.0f, 320.0f }, Vector2{ 180.0f, 30.0f }, PlatformType::SOLID));
        addVine(std::make_unique<Vine>(Vector2{ 260.0f, 210.0f }, 150.0f));
        addPlatform(std::make_unique<Platform>(Vector2{ 390.0f, 110.0f }, Vector2{ 180.0f, 24.0f }, PlatformType::ONE_WAY));
        addAnchor(std::make_unique<AnchorNode>(Vector2{ 560.0f, 40.0f }, AnchorType::GLOWING_MUSHROOM, 160.0f));
        addVine(std::make_unique<Vine>(Vector2{ 700.0f, -40.0f }, 150.0f));
        addPlatform(std::make_unique<Platform>(Vector2{ 820.0f, -160.0f }, Vector2{ 180.0f, 24.0f }, PlatformType::ONE_WAY));
        addAnchor(std::make_unique<AnchorNode>(Vector2{ 980.0f, -240.0f }, AnchorType::STURDY_BRANCH_KNOT, 160.0f));
        addVine(std::make_unique<Vine>(Vector2{ 800.0f, -350.0f }, 150.0f));
        addPlatform(std::make_unique<Platform>(Vector2{ 570.0f, -470.0f }, Vector2{ 180.0f, 24.0f }, PlatformType::ONE_WAY));
        addAnchor(std::make_unique<AnchorNode>(Vector2{ 400.0f, -550.0f }, AnchorType::GLOWING_MUSHROOM, 160.0f));
        addVine(std::make_unique<Vine>(Vector2{ 260.0f, -650.0f }, 150.0f));
        addPlatform(std::make_unique<Platform>(Vector2{ 390.0f, -770.0f }, Vector2{ 180.0f, 24.0f }, PlatformType::ONE_WAY));
        addVine(std::make_unique<Vine>(Vector2{ 760.0f, -860.0f }, 135.0f));
        addPlatform(std::make_unique<Platform>(Vector2{ 960.0f, -960.0f }, Vector2{ 320.0f, 40.0f }, PlatformType::SOLID));

        addCollectable(std::make_unique<Collectable>(Vector2{ 470.0f, 65.0f }, 150));
        addCollectable(std::make_unique<Collectable>(Vector2{ 900.0f, -205.0f }, 200));
        addCollectable(std::make_unique<Collectable>(Vector2{ 650.0f, -515.0f }, 250));
        addCollectable(std::make_unique<Collectable>(Vector2{ 1180.0f, -1015.0f }, 500));

        auto firstDebris = std::make_unique<Hazard>(Vector2{ 390.0f, -400.0f }, Vector2{ 70.0f, 28.0f });
        firstDebris->SetDropTrigger(-220.0f, 80.0f, 420.0f, 240.0f);
        addHazard(std::move(firstDebris));

        auto secondDebris = std::make_unique<Hazard>(Vector2{ 820.0f, -850.0f }, Vector2{ 70.0f, 28.0f });
        secondDebris->SetDropTrigger(-640.0f, -300.0f, 460.0f, 250.0f);
        addHazard(std::move(secondDebris));

        // Golden required tail-snap anchor positioned cleanly along the final climb arc
        auto finalSnap = std::make_unique<AnchorNode>(Vector2{ 610.0f, -865.0f }, AnchorType::GLOWING_MUSHROOM, 175.0f);
        finalSnap->SetRequired(true);
        m_requiredSnapAnchor = addAnchor(std::move(finalSnap));
        return;
    }

    float goalX = 3250.0f;
    if (m_levelIndex == 1) {
        goalX = 2800.0f;
    } else if (m_levelIndex == 2) {
        goalX = 3500.0f;
        addHazard(std::make_unique<Hazard>(Vector2{ 1150.0f, 390.0f }, Vector2{ 210.0f, 40.0f }, HazardType::THORN_CLUSTER));
        addHazard(std::make_unique<Hazard>(Vector2{ 2000.0f, 20.0f }, Vector2{ 220.0f, 40.0f }, HazardType::THORN_CLUSTER));
        addBarrier(std::make_unique<BreakableBarrier>(Vector2{ 2280.0f, 90.0f }, Vector2{ 30.0f, 170.0f }, BarrierType::PREDATORY_FLORA));
    }

    // Shared canopy route
    addPlatform(std::make_unique<Platform>(Vector2{ 20.0f, 320.0f }, Vector2{ 180.0f, 30.0f }, PlatformType::SOLID));
    addPlatform(std::make_unique<Platform>(Vector2{ 0.0f, 60.0f }, Vector2{ 500.0f, 35.0f }, PlatformType::SOLID));
    addVine(std::make_unique<Vine>(Vector2{ 340.0f, 75.0f }, 155.0f));
    addPlatform(std::make_unique<Platform>(Vector2{ 480.0f, 50.0f }, Vector2{ 400.0f, 30.0f }, PlatformType::SOLID));
    addVine(std::make_unique<Vine>(Vector2{ 620.0f, 65.0f }, 160.0f));
    addCollectable(std::make_unique<Collectable>(Vector2{ 420.0f, 170.0f }, 100));
    addCollectable(std::make_unique<Collectable>(Vector2{ 730.0f, 130.0f }, 150));
    addHazard(std::make_unique<Hazard>(Vector2{ 280.0f, 460.0f }, Vector2{ 380.0f, 30.0f }, HazardType::THORN_CLUSTER));
    addHazard(std::make_unique<Hazard>(Vector2{ 830.0f, 80.0f }, Vector2{ 60.0f, 180.0f }, HazardType::THORN_CLUSTER));
    addAnchor(std::make_unique<AnchorNode>(Vector2{ 960.0f, 210.0f }, AnchorType::GLOWING_MUSHROOM, 165.0f));
    addCollectable(std::make_unique<Collectable>(Vector2{ 960.0f, 100.0f }, 200));

    Platform* mainTrunk = addPlatform(std::make_unique<Platform>(
        Vector2{ 1160.0f, -40.0f }, Vector2{ 70.0f, 440.0f }, PlatformType::TREE_BARK));
    if (m_levelIndex == 3) {
        mainTrunk->SetSlippery(true);
    }

    addVine(std::make_unique<Vine>(Vector2{ 1380.0f, 60.0f }, 165.0f));
    addCollectable(std::make_unique<Collectable>(Vector2{ 1300.0f, 180.0f }, 150));
    addPlatform(std::make_unique<Platform>(Vector2{ 1520.0f, 120.0f }, Vector2{ 280.0f, 25.0f }, PlatformType::SOLID));
    addPlatform(std::make_unique<Platform>(Vector2{ 1520.0f, 280.0f }, Vector2{ 280.0f, 25.0f }, PlatformType::SOLID));
    addBarrier(std::make_unique<BreakableBarrier>(Vector2{ 1620.0f, 145.0f }, Vector2{ 24.0f, 135.0f }, BarrierType::BRITTLE_WOOD));
    addBarrier(std::make_unique<BreakableBarrier>(Vector2{ 1740.0f, 145.0f }, Vector2{ 24.0f, 135.0f }, BarrierType::BRITTLE_WOOD));
    addCollectable(std::make_unique<Collectable>(Vector2{ 1680.0f, 200.0f }, 250));
    addHazard(std::make_unique<Hazard>(Vector2{ 1860.0f, 400.0f }, Vector2{ 500.0f, 40.0f }, HazardType::THORN_CLUSTER));
    addHazard(std::make_unique<Hazard>(Vector2{ 1980.0f, 20.0f }, Vector2{ 350.0f, 40.0f }, HazardType::THORN_CLUSTER));
    addAnchor(std::make_unique<AnchorNode>(Vector2{ 1980.0f, 260.0f }, AnchorType::GLOWING_MUSHROOM, 155.0f));
    addAnchor(std::make_unique<AnchorNode>(Vector2{ 2220.0f, 140.0f }, AnchorType::STURDY_BRANCH_KNOT, 155.0f));
    addCollectable(std::make_unique<Collectable>(Vector2{ 2100.0f, 180.0f }, 250));
    addBarrier(std::make_unique<BreakableBarrier>(Vector2{ 2440.0f, 100.0f }, Vector2{ 30.0f, 150.0f }, BarrierType::PREDATORY_FLORA));
    addVine(std::make_unique<Vine>(Vector2{ 2680.0f, 40.0f }, 175.0f));
    addAnchor(std::make_unique<AnchorNode>(Vector2{ 2940.0f, 130.0f }, AnchorType::GLOWING_MUSHROOM, 165.0f));

    if (m_levelIndex == 1) {
        addHazard(std::make_unique<Hazard>(Vector2{ 2500.0f, 420.0f }, Vector2{ 220.0f, 26.0f }, HazardType::THORN_CLUSTER));
        addCollectable(std::make_unique<Collectable>(Vector2{ 2580.0f, 80.0f }, 220));
    } else if (m_levelIndex == 2) {
        addHazard(std::make_unique<Hazard>(Vector2{ 2550.0f, 310.0f }, Vector2{ 260.0f, 30.0f }, HazardType::THORN_CLUSTER));
        addHazard(std::make_unique<Hazard>(Vector2{ 3040.0f, 100.0f }, Vector2{ 110.0f, 145.0f }, HazardType::THORN_CLUSTER));
        addCollectable(std::make_unique<Collectable>(Vector2{ 3180.0f, 95.0f }, 350));
    } else if (m_levelIndex == 3) {
        addAnchor(std::make_unique<AnchorNode>(Vector2{ 500.0f, 210.0f }, AnchorType::GLOWING_MUSHROOM, 160.0f, true));
        addAnchor(std::make_unique<AnchorNode>(Vector2{ 1280.0f, 190.0f }, AnchorType::GLOWING_MUSHROOM, 155.0f, true));
        addAnchor(std::make_unique<AnchorNode>(Vector2{ 2160.0f, 170.0f }, AnchorType::STURDY_BRANCH_KNOT, 155.0f, true));
        addHazard(std::make_unique<Hazard>(Vector2{ 2700.0f, 430.0f }, Vector2{ 280.0f, 26.0f }, HazardType::THORN_CLUSTER));
    } else if (m_levelIndex == 4) {
        const Vector2 logStarts[] = { { 700.0f, 230.0f }, { 1350.0f, 260.0f }, { 2100.0f, 220.0f } };
        const Vector2 logEnds[]   = { { 900.0f, 230.0f }, { 1650.0f, 260.0f }, { 2440.0f, 220.0f } };
        const Vector2 logSizes[]  = { { 110.0f, 36.0f }, { 120.0f, 36.0f }, { 130.0f, 38.0f } };
        const float logSpeeds[]   = { 210.0f, 240.0f, 260.0f };
        for (int i = 0; i < 3; ++i) {
            addHazard(std::make_unique<Hazard>(logStarts[i], logEnds[i], logSizes[i], logSpeeds[i]));
            auto pivot = std::make_unique<AnchorNode>(
                Vector2{ logStarts[i].x + logSizes[i].x * 0.5f, logStarts[i].y + logSizes[i].y * 0.5f },
                AnchorType::GLOWING_MUSHROOM, 155.0f);
            pivot->SetMovingPath({ logEnds[i].x + logSizes[i].x * 0.5f, logEnds[i].y + logSizes[i].y * 0.5f }, logSpeeds[i]);
            addAnchor(std::move(pivot));
        }
    } else if (m_levelIndex == 6) {
        auto addPhantomPlatform = [&addPlatform](Vector2 position, Vector2 size) {
            Platform* platform = addPlatform(std::make_unique<Platform>(position, size, PlatformType::ONE_WAY));
            platform->SetRevealOnApproach();
        };
        addPhantomPlatform({ 2780.0f, 275.0f }, { 135.0f, 20.0f });
        addPhantomPlatform({ 2960.0f, 220.0f }, { 135.0f, 20.0f });
        addPhantomPlatform({ 3100.0f, 265.0f }, { 135.0f, 20.0f });
        addHazard(std::make_unique<Hazard>(Vector2{ 2920.0f, 360.0f }, Vector2{ 320.0f, 24.0f }, HazardType::THORN_CLUSTER));
        addCollectable(std::make_unique<Collectable>(Vector2{ 3010.0f, 150.0f }, 350));
    }

    m_goalSanctuary = { goalX, 210.0f };
    addPlatform(std::make_unique<Platform>(Vector2{ goalX - 70.0f, 210.0f }, Vector2{ 360.0f, 60.0f }, PlatformType::SOLID));
    addPlatform(std::make_unique<Platform>(Vector2{ goalX + 20.0f, 120.0f }, Vector2{ 160.0f, 20.0f }, PlatformType::ONE_WAY));
    addCollectable(std::make_unique<Collectable>(Vector2{ goalX + 180.0f, 70.0f }, 500));
}

void PlayState::CheckBarrierSmash() {
    if (!m_player) return;

    const Rectangle playerBounds = m_player->GetBounds();
    const bool canSmash = m_player->IsPouncing() || (m_player->GetSpeed() > 650.0f);

    for (auto* b : m_barriers) {
        if (!b || !b->IsActive() || b->IsBroken()) continue;

        const Rectangle bBounds = b->GetBounds();
        if (!PhysicsEngine::CheckAABB(playerBounds, bBounds)) continue;

        if (canSmash) {
            b->Break();
            AddScreenShake(9.5f);
            m_hitStopTimer = 0.04f;
            m_score += 150;
        } else {
            // Properly separate player outside the barrier to avoid oscillating inside it
            const float playerCenterX = playerBounds.x + playerBounds.width * 0.5f;
            const float barrierCenterX = bBounds.x + bBounds.width * 0.5f;
            Vector2 pos = m_player->GetPosition();
            Vector2 vel = m_player->GetVelocity();

            if (playerCenterX < barrierCenterX) {
                pos.x = bBounds.x - playerBounds.width - 1.0f;
                vel.x = -std::max(140.0f, std::abs(vel.x) * 0.55f);
            } else {
                pos.x = bBounds.x + bBounds.width + 1.0f;
                vel.x = std::max(140.0f, std::abs(vel.x) * 0.55f);
            }
            m_player->SetPosition(pos);
            m_player->SetVelocity(vel);
            b->TriggerHitShake();
            AddScreenShake(4.0f);
            ParticleSystem::GetInstance().EmitBurst(
                { playerCenterX, playerBounds.y + playerBounds.height * 0.5f },
                8, Color{ 210, 165, 110, 220 }, 60.0f, 160.0f, 0.22f
            );
        }
    }
}

void PlayState::CheckHazards() {
    if (!m_player || !m_player->IsActive() || m_reachedSanctuary) return;

    const Rectangle playerBounds = m_player->GetBounds();
    const Vector2 pCenter = { playerBounds.x + playerBounds.width * 0.5f, playerBounds.y + playerBounds.height * 0.5f };

    // 1. Thorn Hazards
    for (auto* h : m_hazards) {
        if (!h || !h->IsActive()) continue;
        if (m_levelIndex == 4 && h->IsMoving() &&
            (m_player->GetMovementState() == PlayerMovementState::TAIL_PIVOTING || m_player->IsTailSnapGraceActive())) {
            continue;
        }

        if (PhysicsEngine::CheckAABB(playerBounds, h->GetBounds())) {
            ParticleSystem::GetInstance().EmitBurst(pCenter, 28, Color{ 220, 30, 65, 255 }, 120.0f, 340.0f, 0.42f);
            ResetRun(false);
            AddScreenShake(11.0f);
            return;
        }
    }

    // 2. Rising Bio-Engineered Rot Wave
    if (m_rotWave.IsSubmerged(m_player->GetPosition(), m_player->GetSize())) {
        ParticleSystem::GetInstance().EmitBurst(pCenter, 32, Color{ 152, 68, 193, 255 }, 140.0f, 360.0f, 0.45f);
        ResetRun(false);
        AddScreenShake(13.0f);
        return;
    }

    // 3. Fall out of world boundary
    if (m_player->GetPosition().y > 820.0f) {
        ResetRun(false);
    }
}

void PlayState::UpdateCamera(float dt, bool snapImmediately) {
    if (!m_player) return;

    m_camera.offset = { GetScreenWidth() * 0.42f, GetScreenHeight() * 0.54f };

    const Vector2 pVel = m_player->GetVelocity();
    const float lookAheadX = std::clamp(pVel.x * 0.30f, -200.0f, 260.0f);
    const float lookAheadY = std::clamp(pVel.y * 0.16f, -110.0f, 110.0f);

    const Vector2 target = {
        m_player->GetPosition().x + m_player->GetSize().x * 0.5f + lookAheadX,
        m_player->GetPosition().y + m_player->GetSize().y * 0.5f + lookAheadY - 32.0f
    };

    if (snapImmediately) {
        m_cameraBasePos = target;
    } else {
        m_cameraBasePos.x += (target.x - m_cameraBasePos.x) * ExpLerpFactor(7.5f, dt);
        m_cameraBasePos.y += (target.y - m_cameraBasePos.y) * ExpLerpFactor(5.5f, dt);
    }

    // Clamp bottom so horizontal levels don't expose empty space beneath the floor
    if (m_levelIndex != 5) {
        m_cameraBasePos.y = std::min(m_cameraBasePos.y, 290.0f);
    }

    // Apply screen shake strictly as a render offset so it never corrupts lerp state
    float sx = 0.0f;
    float sy = 0.0f;
    if (m_screenShake > 0.0f) {
        sx = (static_cast<float>(GetRandomValue(-100, 100)) / 100.0f) * m_screenShake;
        sy = (static_cast<float>(GetRandomValue(-100, 100)) / 100.0f) * m_screenShake;
        m_screenShake = std::max(0.0f, m_screenShake - dt * 28.0f);
    }

    m_camera.target = { m_cameraBasePos.x + sx, m_cameraBasePos.y + sy };
}

void PlayState::Update(float dt) {
    if (IsKeyPressed(KEY_F1) || IsKeyPressed(KEY_TAB)) {
        m_debugMode = !m_debugMode;
    }

    if (IsKeyPressed(KEY_R)) {
        ResetRun(true);
        return;
    }

    const Rectangle menuButton = {
        static_cast<float>(GetScreenWidth() - 150),
        14.0f,
        136.0f,
        36.0f
    };
    const bool clickedMenuButton = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
                                   CheckCollisionPointRec(GetMousePosition(), menuButton);
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_M) || clickedMenuButton) {
        if (m_manager) {
            m_manager->ChangeState(std::make_unique<MenuState>());
            return;
        }
    }

    // Allow advancing to the next level from the Sanctuary Victory overlay
    if (m_reachedSanctuary) {
        ParticleSystem::GetInstance().Update(dt);
        UpdateCamera(dt, false);
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_N)) {
            if (m_manager) {
                const int nextLevel = (m_levelIndex + 1) % LEVEL_COUNT;
                m_manager->ChangeState(std::make_unique<PlayState>(nextLevel));
                return;
            }
        }
        return;
    }

    // Micro hit-stop freeze frame when smashing a barrier
    if (m_hitStopTimer > 0.0f) {
        m_hitStopTimer = std::max(0.0f, m_hitStopTimer - dt);
        ParticleSystem::GetInstance().Update(dt * 0.25f);
        UpdateCamera(dt, false);
        return;
    }

    m_runTimer += dt;

    // Gather player input once per frame so edge-triggered keys never double-fire
    if (m_player && m_player->IsActive()) {
        m_player->HandleInput(dt, m_vines, m_anchorNodes);
        if (m_requiredSnapAnchor && !m_requiredSnapAnchor->CanSnap()) {
            m_requiredSnapCompleted = true;
        }
    }

    // Sub-step simulation at max 1/120s for rock-solid pendulums & collision stability
    constexpr int subSteps = 2;
    const float subDt = dt / static_cast<float>(subSteps);

    for (int s = 0; s < subSteps; ++s) {
        for (auto* vine : m_vines) {
            if (vine && vine->IsActive()) {
                vine->Update(subDt);
            }
        }

        if (m_levelIndex == 6 && m_player) {
            const float approachX = m_player->GetPosition().x + 260.0f;
            for (auto* platform : m_platforms) {
                if (platform && platform->CanBeRevealed() && approachX >= platform->GetPosition().x) {
                    platform->RevealFor(2.6f);
                }
            }
        }
        for (auto* platform : m_platforms) {
            if (platform && platform->IsActive()) {
                platform->Update(subDt);
            }
        }

        for (auto* node : m_anchorNodes) {
            if (node && node->IsActive()) {
                node->Update(subDt);
            }
        }

        for (auto* b : m_barriers) {
            if (b && b->IsActive()) {
                b->Update(subDt);
            }
        }

        for (auto* h : m_hazards) {
            if (h && h->IsActive()) {
                if (m_levelIndex == 5 && m_player) {
                    h->TryTriggerDrop(m_player->GetPosition(), m_player->GetVelocity());
                }
                h->Update(subDt);
            }
        }

        if (m_player && m_player->IsActive()) {
            const PlayerMovementState state = m_player->GetMovementState();

            // Level 3 oiled bark forces rapid slip down either face of the marked trunk
            if (m_levelIndex == 3 && state == PlayerMovementState::WALL_SLIDING &&
                m_player->GetPosition().x >= 1120.0f && m_player->GetPosition().x <= 1250.0f) {
                m_player->SetVelocityY(std::max(m_player->GetVelocity().y, 460.0f));
            }

            if (state == PlayerMovementState::AIRBORNE || state == PlayerMovementState::WALL_SLIDING) {
                m_physics.ApplyGravity(m_player, subDt);
                m_physics.UpdateEntityPhysics(m_player, m_platforms, subDt);
            } else if (state == PlayerMovementState::POUNCING) {
                // Smash breakable barriers first, then resolve solid platform collisions so pounce never tunnels
                CheckBarrierSmash();
                m_physics.UpdateEntityPhysics(m_player, m_platforms, subDt);
                if (m_player->IsWallLeft() || m_player->IsWallRight() || m_player->IsGrounded() || m_player->IsCeilingHit()) {
                    m_player->CancelPounce();
                    AddScreenShake(5.0f);
                }
            }

            m_player->Update(subDt);
        }

        CheckBarrierSmash();
        CheckHazards();
        if (m_hitStopTimer > 0.0f) break;
    }

    if (m_player) {
        m_rotWave.Update(dt, m_player->GetPosition());
    }

    for (auto* item : m_collectables) {
        if (item && item->IsActive()) {
            item->Update(dt);
            if (m_player && PhysicsEngine::CheckAABB(m_player->GetBounds(), item->GetBounds())) {
                item->Collect();
                m_score += item->GetScoreValue();
                const Vector2 c = { item->GetBounds().x + 11.0f, item->GetBounds().y + 13.0f };
                ParticleSystem::GetInstance().EmitBurst(c, 14, GOLD, 80.0f, 240.0f, 0.34f);
            }
        }
    }

    // Sanctuary Goal Check
    if (m_player && !m_reachedSanctuary) {
        const bool reachedX = m_player->GetPosition().x >= m_goalSanctuary.x - 10.0f;
        const bool reachedY = m_player->GetPosition().y <= m_goalSanctuary.y + 40.0f;
        if (reachedX && reachedY && (m_levelIndex != 5 || m_requiredSnapCompleted)) {
            m_reachedSanctuary = true;
            ParticleSystem::GetInstance().EmitBurst(m_goalSanctuary, 65, GOLD, 150.0f, 450.0f, 0.85f);
            AddScreenShake(10.0f);
        }
    }

    ParticleSystem::GetInstance().Update(dt);
    UpdateCamera(dt, false);
}

void PlayState::DrawBackground() const {
    Texture2D& bg0 = ResourceManager::GetInstance().GetTexture("bg_layer_0");
    Texture2D& bg1 = ResourceManager::GetInstance().GetTexture("bg_layer_1");
    Texture2D& bg2 = ResourceManager::GetInstance().GetTexture("bg_layer_2");

    ClearBackground(Color{ 10, 16, 26, 255 });

    if (bg0.id != 0) DrawParallaxLayer(bg0, 0.06f, 0.03f);
    if (bg1.id != 0) DrawParallaxLayer(bg1, 0.20f, 0.08f);
    if (bg2.id != 0) DrawParallaxLayer(bg2, 0.42f, 0.14f);
}

void PlayState::DrawParallaxLayer(const Texture2D& tex, float parallaxRate, float yFactor) const {
    if (tex.id == 0 || tex.height <= 0) return;

    // Overscan vertically so parallax shifts never reveal bare gaps at top or bottom
    const float maxShift = 56.0f;
    const float drawHeight = static_cast<float>(GetScreenHeight()) + maxShift * 2.0f;
    const float scale = drawHeight / static_cast<float>(tex.height);
    const float drawWidth = static_cast<float>(tex.width) * scale;

    float offset = -std::fmod(m_cameraBasePos.x * parallaxRate, drawWidth);
    if (offset > 0.0f) offset -= drawWidth;

    const float yOffset = -maxShift + std::clamp((250.0f - m_cameraBasePos.y) * yFactor, -maxShift, maxShift);

    for (float x = offset - drawWidth; x < GetScreenWidth() + drawWidth; x += drawWidth) {
        const Rectangle src = { 0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height) };
        const Rectangle dest = { x, yOffset, drawWidth, drawHeight };
        DrawTexturePro(tex, src, dest, { 0.0f, 0.0f }, 0.0f, WHITE);
    }
}

void PlayState::DrawJungleScenery() const {
    constexpr float groundY = 490.0f;
    constexpr float backTreeSpacing = 590.0f;
    constexpr float frontTreeSpacing = 430.0f;
    const float viewLeft = m_camera.target.x - m_camera.offset.x - 180.0f;
    const float viewRight = viewLeft + GetScreenWidth() + 360.0f;

    auto drawTree = [](int treeIndex, float centerX, float baseY, float height, Color tint) {
        const int spriteIndex = ((treeIndex % 8) + 8) % 8;
        Texture2D& tree = ResourceManager::GetInstance().GetTexture("jungle_tree_" + std::to_string(spriteIndex));
        if (tree.id == 0 || tree.height <= 0) return;

        const float width = height * static_cast<float>(tree.width) / static_cast<float>(tree.height);
        const Rectangle source = { 0.0f, 0.0f, static_cast<float>(tree.width), static_cast<float>(tree.height) };
        const Rectangle destination = { centerX - width * 0.5f, baseY - height, width, height };
        DrawTexturePro(tree, source, destination, { 0.0f, 0.0f }, 0.0f, tint);
    };

    const int firstBackTree = static_cast<int>(std::floor(viewLeft / backTreeSpacing));
    const int lastBackTree = static_cast<int>(std::ceil(viewRight / backTreeSpacing));
    for (int tree = firstBackTree; tree <= lastBackTree; ++tree) {
        drawTree(tree + 3, tree * backTreeSpacing + 240.0f, groundY + 18.0f, 430.0f, Color{ 120, 152, 128, 175 });
    }

    const int firstFrontTree = static_cast<int>(std::floor(viewLeft / frontTreeSpacing));
    const int lastFrontTree = static_cast<int>(std::ceil(viewRight / frontTreeSpacing));
    for (int tree = firstFrontTree; tree <= lastFrontTree; ++tree) {
        drawTree(tree, tree * frontTreeSpacing + 205.0f, groundY + 25.0f, 515.0f, Color{ 230, 240, 230, 235 });
    }

    // Lush pixel-art hanging vines framing the upper canopy along horizontal levels
    if (m_levelIndex != 5) {
        Texture2D& hanging = ResourceManager::GetInstance().GetTexture("jungle_hanging_vines");
        if (hanging.id != 0 && hanging.height > 0) {
            constexpr float tileW = 240.0f;
            const float tileH = tileW * static_cast<float>(hanging.height) / static_cast<float>(hanging.width);
            const float topY = m_camera.target.y - m_camera.offset.y - 45.0f;
            const int firstTile = static_cast<int>(std::floor(viewLeft / tileW));
            const int lastTile = static_cast<int>(std::ceil(viewRight / tileW));
            for (int t = firstTile; t <= lastTile; ++t) {
                const bool flip = (t & 1) != 0;
                const Rectangle src = { 0.0f, 0.0f,
                                        static_cast<float>(flip ? -hanging.width : hanging.width),
                                        static_cast<float>(hanging.height) };
                const Rectangle dst = { t * tileW, topY, tileW, tileH * 0.52f };
                DrawTexturePro(hanging, src, dst, { 0.0f, 0.0f }, 0.0f, Color{ 200, 230, 200, 120 });
            }
        }
    }

    // Soft undergrowth tufts along the ground line
    const int firstClump = static_cast<int>(std::floor(viewLeft / 170.0f));
    const int lastClump = static_cast<int>(std::ceil(viewRight / 170.0f));
    for (int clump = firstClump; clump <= lastClump; ++clump) {
        const float x = clump * 170.0f;
        DrawEllipse(static_cast<int>(x), static_cast<int>(groundY), 38.0f, 24.0f, Color{ 25, 82, 43, 215 });
        DrawEllipse(static_cast<int>(x + 25.0f), static_cast<int>(groundY + 7.0f), 32.0f, 20.0f, Color{ 35, 112, 50, 215 });
        DrawEllipse(static_cast<int>(x - 23.0f), static_cast<int>(groundY + 10.0f), 28.0f, 18.0f, Color{ 47, 126, 54, 215 });
    }
}

void PlayState::DrawSanctuary() const {
    const float sx = m_goalSanctuary.x + 75.0f;
    const float baseY = m_goalSanctuary.y;
    const float pulse = 90.0f + std::sin(GetTime() * 3.5f) * 12.0f;
    const bool locked = (m_levelIndex == 5 && !m_requiredSnapCompleted);
    const Color bannerCol = locked ? Color{ 160, 160, 175, 220 } : Color{ 46, 204, 113, 255 };
    const Color glowCol = locked ? Color{ 180, 180, 200, 45 } : Color{ 255, 215, 0, 85 };

    DrawGlowCircle({ sx, baseY - 30.0f }, pulse, glowCol, BLANK);
    DrawRectangle(static_cast<int>(sx - 4.0f), static_cast<int>(baseY - 62.0f), 8, 62, GOLD);
    DrawCircleV({ sx, baseY - 64.0f }, 6.0f, locked ? LIGHTGRAY : Color{ 255, 240, 130, 255 });
    DrawTriangle({ sx + 4.0f, baseY - 60.0f },
                 { sx + 44.0f, baseY - 44.0f },
                 { sx + 4.0f, baseY - 28.0f },
                 bannerCol);

    const char* label = locked ? "LOCKED SANCTUARY" : "CANOPY SANCTUARY";
    const int tw = MeasureText(label, 12);
    DrawText(label, static_cast<int>(sx - tw * 0.5f), static_cast<int>(baseY - 88.0f), 12, locked ? LIGHTGRAY : GOLD);
}

void PlayState::DrawObjectiveIndicator() const {
    if (m_levelIndex != 5 || m_requiredSnapCompleted || !m_requiredSnapAnchor || !m_player) return;

    const Vector2 anchorScreen = GetWorldToScreen2D(m_requiredSnapAnchor->GetCenter(), m_camera);
    const float w = static_cast<float>(GetScreenWidth());
    const float h = static_cast<float>(GetScreenHeight());

    if (anchorScreen.x >= 40.0f && anchorScreen.x <= w - 40.0f &&
        anchorScreen.y >= 40.0f && anchorScreen.y <= h - 40.0f) {
        return; // Already visible on screen
    }

    const Vector2 screenCenter = { w * 0.5f, h * 0.5f };
    const Vector2 dir = Vector2Normalize(Vector2Subtract(anchorScreen, screenCenter));
    const Vector2 indicatorPos = {
        std::clamp(screenCenter.x + dir.x * (w * 0.42f), 50.0f, w - 50.0f),
        std::clamp(screenCenter.y + dir.y * (h * 0.36f), 80.0f, h - 70.0f)
    };
    const Vector2 perp = { -dir.y, dir.x };
    const Vector2 tip = Vector2Add(indicatorPos, Vector2Scale(dir, 14.0f));
    const Vector2 left = Vector2Add(indicatorPos, Vector2Add(Vector2Scale(dir, -8.0f), Vector2Scale(perp, 8.0f)));
    const Vector2 right = Vector2Add(indicatorPos, Vector2Add(Vector2Scale(dir, -8.0f), Vector2Scale(perp, -8.0f)));

    DrawTriangle(tip, right, left, GOLD);
    DrawText("KEY", static_cast<int>(indicatorPos.x - 10), static_cast<int>(indicatorPos.y + 12), 10, GOLD);
}

void PlayState::Draw() {
    DrawBackground();

    BeginMode2D(m_camera);
    DrawJungleScenery();

    for (auto* plat : m_platforms) if (plat && plat->IsActive()) plat->Draw();
    for (auto* h : m_hazards) if (h && h->IsActive()) h->Draw();
    for (auto* b : m_barriers) if (b && b->IsActive()) b->Draw();
    for (auto* node : m_anchorNodes) if (node && node->IsActive()) node->Draw();
    for (auto* vine : m_vines) if (vine && vine->IsActive()) vine->Draw();
    for (auto* item : m_collectables) if (item && item->IsActive()) item->Draw();

    m_rotWave.Draw(m_camera);
    DrawSanctuary();
    ParticleSystem::GetInstance().Draw();

    if (m_player && m_player->IsActive()) m_player->Draw();

    if (m_debugMode) {
        if (m_player) m_player->DrawDebug();
        for (auto* v : m_vines) if (v) v->DrawDebug();
        for (auto* a : m_anchorNodes) if (a) a->DrawDebug();
        for (auto* b : m_barriers) if (b) b->DrawDebug();
        for (auto* h : m_hazards) if (h) h->DrawDebug();
    }
    EndMode2D();

    if (m_levelIndex == 6) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{ 170, 190, 215, 28 });
        DrawGlowCircle({ GetScreenWidth() * 0.25f, GetScreenHeight() * 0.5f }, 200.0f, Color{ 185, 205, 225, 30 }, BLANK);
        DrawGlowCircle({ GetScreenWidth() * 0.75f, GetScreenHeight() / 3.0f }, 250.0f, Color{ 185, 205, 225, 22 }, BLANK);
    }

    DrawObjectiveIndicator();
    DrawHUD();
}

void PlayState::DrawHUD() const {
    if (!m_player) return;

    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();

    // --- TOP-LEFT STATUS & GAUGES ---
    const Rectangle hudPanel = { 14.0f, 14.0f, 360.0f, 122.0f };
    DrawRectangleRounded(hudPanel, 0.12f, 6, Color{ 12, 18, 28, 228 });
    DrawRectangleRoundedLinesEx(hudPanel, 0.12f, 6, 1.5f, Color{ 50, 72, 98, 255 });

    DrawText("CANOPY SNAP", 26, 22, 16, Color{ 0, 255, 220, 255 });
    DrawText(TextFormat("LVL %d: %s", m_levelIndex + 1, m_levelName.c_str()), 26, 42, 10, Color{ 175, 215, 255, 255 });

    PlayerMovementState state = m_player->GetMovementState();
    const char* stateStr = "AIRBORNE";
    Color stateColor = SKYBLUE;
    if (state == PlayerMovementState::BRACHIATING) {
        stateStr = "SWINGING";
        stateColor = Color{ 46, 204, 113, 255 };
    } else if (state == PlayerMovementState::TAIL_PIVOTING) {
        stateStr = "TAIL PIVOT";
        stateColor = Color{ 0, 255, 230, 255 };
    } else if (state == PlayerMovementState::WALL_SLIDING) {
        stateStr = "BARK CLING";
        stateColor = Color{ 230, 126, 34, 255 };
    } else if (state == PlayerMovementState::POUNCING) {
        stateStr = "POUNCE SMASH!";
        stateColor = Color{ 255, 85, 20, 255 };
    }

    const Rectangle pillRect = { 188.0f, 20.0f, 172.0f, 22.0f };
    DrawRectangleRounded(pillRect, 0.35f, 4, Color{ 20, 28, 42, 255 });
    DrawRectangleRoundedLinesEx(pillRect, 0.35f, 4, 1.2f, stateColor);
    const int stateW = MeasureText(stateStr, 11);
    DrawText(stateStr, static_cast<int>(pillRect.x + (pillRect.width - stateW) * 0.5f), 26, 11, stateColor);

    const float currentSpeed = m_player->GetSpeed();
    DrawText(TextFormat("SPEED: %.0f px/s", currentSpeed), 26, 58, 12,
             (currentSpeed > 450.0f) ? Color{ 255, 215, 0, 255 } : LIGHTGRAY);
    const float speedRatio = std::clamp(currentSpeed / 900.0f, 0.0f, 1.0f);
    DrawRectangleRounded({ 156.0f, 60.0f, 204.0f, 9.0f }, 0.4f, 4, Color{ 28, 36, 50, 255 });
    if (speedRatio > 0.01f) {
        DrawRectangleRounded({ 156.0f, 60.0f, 204.0f * speedRatio, 9.0f }, 0.4f, 4,
                             (currentSpeed > 500.0f) ? Color{ 255, 145, 25, 255 } : Color{ 52, 162, 228, 255 });
    }

    const float pounceMeter = m_player->GetPounceMeter();
    DrawText("POUNCE:", 26, 80, 12, (pounceMeter >= 25.0f) ? Color{ 255, 175, 40, 255 } : GRAY);
    DrawRectangleRounded({ 156.0f, 79.0f, 204.0f, 15.0f }, 0.35f, 4, Color{ 28, 36, 50, 255 });
    const Color pounceColor = (pounceMeter >= 25.0f) ? Color{ 255, 140, 20, 255 } : Color{ 150, 96, 32, 210 };
    if (pounceMeter > 0.5f) {
        DrawRectangleRounded({ 156.0f, 79.0f, 204.0f * (pounceMeter / 100.0f), 15.0f }, 0.35f, 4, pounceColor);
    }
    DrawRectangleRoundedLinesEx({ 156.0f, 79.0f, 204.0f, 15.0f }, 0.35f, 4, 1.0f, Color{ 70, 84, 110, 255 });
    if (pounceMeter >= 25.0f) {
        const char* readyTxt = "READY [Q / F]";
        const int rw = MeasureText(readyTxt, 10);
        DrawText(readyTxt, static_cast<int>(156.0f + (204.0f - rw) * 0.5f), 82, 10, WHITE);
    }

    DrawText(TextFormat("TIME: %.1fs   |   SCORE: %d", m_runTimer, m_score), 26, 108, 12, GOLD);

    // --- TOP-RIGHT MENU BUTTON ---
    const Rectangle menuButton = { static_cast<float>(sw - 150), 14.0f, 136.0f, 36.0f };
    const bool hovered = CheckCollisionPointRec(GetMousePosition(), menuButton);
    DrawRectangleRounded(menuButton, 0.28f, 4, hovered ? Color{ 0, 140, 128, 255 } : Color{ 18, 36, 48, 240 });
    DrawRectangleRoundedLinesEx(menuButton, 0.28f, 4, 1.8f, Color{ 0, 255, 220, 255 });
    const char* menuTxt = "MAIN MENU";
    DrawText(menuTxt, static_cast<int>(menuButton.x + (menuButton.width - MeasureText(menuTxt, 12)) * 0.5f),
             static_cast<int>(menuButton.y + 12), 12, WHITE);

    if (m_levelIndex == 5 && !m_requiredSnapCompleted) {
        const char* objTxt = "OBJECTIVE: TRIGGER GOLDEN TAIL-SNAP";
        DrawText(objTxt, sw - MeasureText(objTxt, 11) - 18, 60, 11, GOLD);
    }

    // --- BOTTOM CONTROLS QUICK BAR ---
    const char* controlsTxt = "[Space/W/Up] Jump  |  [Hold Space/LMB] Swing  |  [E/RMB/Shift] Tail Snap  |  [Q/F] Pounce  |  [R] Reset  |  [Esc/M] Menu";
    const int cw = MeasureText(controlsTxt, 10);
    const int barW = std::min(sw - 28, cw + 28);
    const int barX = (sw - barW) / 2;
    DrawRectangleRounded({ static_cast<float>(barX), static_cast<float>(sh - 36), static_cast<float>(barW), 24.0f },
                         0.35f, 4, Color{ 12, 18, 28, 210 });
    DrawText(controlsTxt, (sw - cw) / 2, sh - 29, 10, Color{ 185, 205, 225, 255 });

    // --- ROT PROXIMITY WARNING ---
    const float distToRot = m_rotWave.GetCurrentY() - (m_player->GetPosition().y + m_player->GetSize().y);
    if (distToRot < 140.0f && distToRot > 0.0f && !m_reachedSanctuary) {
        const float alertPulse = std::sin(GetTime() * 10.0f) * 0.5f + 0.5f;
        const Color warnCol = Color{ 238, 82, 68, static_cast<unsigned char>(180 + alertPulse * 75) };
        const Rectangle warnRect = { sw * 0.5f - 135.0f, 18.0f, 270.0f, 26.0f };
        DrawRectangleRounded(warnRect, 0.35f, 4, Color{ 38, 12, 22, 225 });
        DrawRectangleRoundedLinesEx(warnRect, 0.35f, 4, 1.5f, warnCol);
        const char* warnTxt = "! SPORE ROT TIDE RISING !";
        DrawText(warnTxt, (sw - MeasureText(warnTxt, 12)) / 2, 25, 12, warnCol);
    }

    // --- VICTORY SANCTUARY OVERLAY ---
    if (m_reachedSanctuary) {
        DrawRectangle(0, 0, sw, sh, Color{ 8, 12, 20, 120 });
        const Rectangle card = { sw * 0.5f - 250.0f, sh * 0.5f - 100.0f, 500.0f, 200.0f };
        DrawRectangleRounded(card, 0.1f, 8, Color{ 12, 20, 32, 245 });
        DrawRectangleRoundedLinesEx(card, 0.1f, 8, 2.5f, GOLD);

        const char* title = "CANOPY SANCTUARY REACHED!";
        const char* sub = "You escaped the bio-engineered spore rot!";
        const char* stats = TextFormat("Run Time: %.2f s   |   Score: %d", m_runTimer, m_score);
        const char* nextHint = (m_levelIndex + 1 < LEVEL_COUNT)
            ? "[Enter / N] Next Level   |   [R] Replay   |   [M / Esc] Menu"
            : "[Enter / N] Back to Level 1   |   [R] Replay   |   [M / Esc] Menu";

        DrawText(title, (sw - MeasureText(title, 22)) / 2, static_cast<int>(card.y + 28), 22, GOLD);
        DrawText(sub, (sw - MeasureText(sub, 13)) / 2, static_cast<int>(card.y + 68), 13, RAYWHITE);
        DrawText(stats, (sw - MeasureText(stats, 15)) / 2, static_cast<int>(card.y + 104), 15, Color{ 0, 255, 220, 255 });
        DrawText(nextHint, (sw - MeasureText(nextHint, 12)) / 2, static_cast<int>(card.y + 150), 12, Color{ 255, 220, 95, 255 });
    }
}
