#pragma once

#include "GameState.h"
#include "raylib.h"
#include <string>
#include <vector>

class MenuState : public GameState {
public:
    MenuState();
    ~MenuState() override = default;

    void Init(GameStateManager* manager) override;
    void Cleanup() override;

    void Update(float dt) override;
    void Draw() override;

private:
    struct LevelOption {
        std::string name;
        std::string description;
        Color accent;
    };

    std::vector<LevelOption> m_levels;
    int m_selectedLevel = 0;
    float m_scrollX = 0.0f;
    float m_animTime = 0.0f;

    Rectangle GetCardRect(int index) const;
    void StartSelectedLevel();
    void UpdateSelectionFromMouse();
    void DrawBackdrop() const;
    void DrawLevelCard(const LevelOption& level, Rectangle bounds, bool selected) const;
};
