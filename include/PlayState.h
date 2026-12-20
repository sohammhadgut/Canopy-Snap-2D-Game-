#pragma once

#include "AnchorNode.h"
#include "BreakableBarrier.h"
#include "Collectable.h"
#include "GameState.h"
#include "Hazard.h"
#include "PhysicsEngine.h"
#include "Platform.h"
#include "Player.h"
#include "RotWave.h"
#include "Vine.h"
#include <memory>
#include <string>
#include <vector>

class PlayState : public GameState {
public:
    explicit PlayState(int levelIndex = 0);
    ~PlayState() override = default;

    void Init(GameStateManager* manager) override;
    void Cleanup() override;

    void Update(float dt) override;
    void Draw() override;

    int GetLevelIndex() const { return m_levelIndex; }
    const std::string& GetLevelName() const { return m_levelName; }

    static constexpr int LEVEL_COUNT = 7;

private:
    PhysicsEngine m_physics;
    int m_levelIndex = 0;
    std::string m_levelName;
    std::vector<std::unique_ptr<Entity>> m_entities;

    // Non-owning pointers for fast access
    Player* m_player = nullptr;
    std::vector<Platform*> m_platforms;
    std::vector<Vine*> m_vines;
    std::vector<AnchorNode*> m_anchorNodes;
    AnchorNode* m_requiredSnapAnchor = nullptr;
    std::vector<BreakableBarrier*> m_barriers;
    std::vector<Hazard*> m_hazards;
    std::vector<Collectable*> m_collectables;

    RotWave m_rotWave;
    Camera2D m_camera{};
    Vector2 m_cameraBasePos{};
    Vector2 m_spawnPos{};
    float m_rotStartY = 520.0f;
    float m_rotMaxRiseY = 310.0f;
    float m_rotRiseSpeed = 8.0f;
    float m_rotCreepSpeedX = 40.0f;

    bool m_debugMode = false;
    int m_score = 0;
    float m_runTimer = 0.0f;
    float m_screenShake = 0.0f;
    float m_hitStopTimer = 0.0f;
    bool m_reachedSanctuary = false;
    bool m_requiredSnapCompleted = false;
    Vector2 m_goalSanctuary{};

    void BuildCanopyCourse();
    void ResetRun(bool fullReset);
    void UpdateCamera(float dt, bool snapImmediately = false);
    void DrawBackground() const;
    void DrawParallaxLayer(const Texture2D& tex, float parallaxRate, float yFactor = 0.12f) const;
    void DrawJungleScenery() const;
    void DrawSanctuary() const;
    void DrawHUD() const;
    void DrawObjectiveIndicator() const;
    void CheckBarrierSmash();
    void CheckHazards();
    void AddScreenShake(float amount);
};
