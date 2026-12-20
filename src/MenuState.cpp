#include "MenuState.h"
#include "GameStateManager.h"
#include "PlayState.h"
#include "ResourceManager.h"
#include <algorithm>
#include <cmath>

MenuState::MenuState() {
    m_levels = {
        { "1. High Roost Run",   "Learn vines, momentum, and pounces.",   Color{  46, 204, 113, 255 } },
        { "2. Bramble Sprint",   "Fast gaps, sharp turns, tight hazards.", Color{  52, 162, 228, 255 } },
        { "3. Sanctum Gauntlet", "The final climb to the sanctuary.",      Color{ 255, 145,  25, 255 } },
        { "4. Misdirection Mire","Fake anchors and slick, oiled bark.",    Color{ 195,  95, 165, 255 } },
        { "5. Panic Pendulum",   "Moving thorn logs as risky pivots.",     Color{ 255,  95,  70, 255 } },
        { "6. Sunk Cost Spire",  "Vertical climb through falling debris.", Color{ 240, 195,  70, 255 } },
        { "7. Phantom Branch",   "Platforms vanish shortly after reveal.", Color{ 130, 175, 255, 255 } }
    };
}

void MenuState::Init(GameStateManager* manager) {
    m_manager = manager;
    m_selectedLevel = 0;
    m_animTime = 0.0f;
}

void MenuState::Cleanup() {
    m_levels.clear();
}

Rectangle MenuState::GetCardRect(int index) const {
    const int sw = GetScreenWidth();
    constexpr float cardW = 248.0f;
    constexpr float cardH = 92.0f;
    constexpr float gapX = 22.0f;
    constexpr float gapY = 18.0f;
    const float totalW = cardW * 3.0f + gapX * 2.0f;
    const float startX = (static_cast<float>(sw) - totalW) * 0.5f;
    const float startY = 168.0f;

    return {
        startX + static_cast<float>(index % 3) * (cardW + gapX),
        startY + static_cast<float>(index / 3) * (cardH + gapY),
        cardW,
        cardH
    };
}

void MenuState::Update(float dt) {
    m_animTime += dt;
    m_scrollX += dt * 32.0f;

    const int maxIdx = static_cast<int>(m_levels.size()) - 1;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        m_selectedLevel = std::min(m_selectedLevel + 3, maxIdx);
    }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        m_selectedLevel = std::max(m_selectedLevel - 3, 0);
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
        m_selectedLevel = std::min(m_selectedLevel + 1, maxIdx);
    }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
        m_selectedLevel = std::max(m_selectedLevel - 1, 0);
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        StartSelectedLevel();
        return;
    }

    UpdateSelectionFromMouse();

    if (IsKeyPressed(KEY_ESCAPE) && m_manager) {
        m_manager->Quit();
    }
}

void MenuState::UpdateSelectionFromMouse() {
    if (m_levels.empty()) return;

    const Vector2 mouse = GetMousePosition();
    for (int i = 0; i < static_cast<int>(m_levels.size()); ++i) {
        if (CheckCollisionPointRec(mouse, GetCardRect(i))) {
            m_selectedLevel = i;
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                StartSelectedLevel();
            }
            return;
        }
    }
}

void MenuState::StartSelectedLevel() {
    if (!m_manager) return;
    m_manager->ChangeState(std::make_unique<PlayState>(m_selectedLevel));
}

void MenuState::DrawBackdrop() const {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();

    ClearBackground(Color{ 8, 14, 22, 255 });

    auto drawLayer = [this, sw, sh](const char* name, float rate) {
        Texture2D& tex = ResourceManager::GetInstance().GetTexture(name);
        if (tex.id == 0 || tex.height <= 0) return;

        const float scale = static_cast<float>(sh) / static_cast<float>(tex.height);
        const float drawW = static_cast<float>(tex.width) * scale;
        float offset = -std::fmod(m_scrollX * rate, drawW);
        if (offset > 0.0f) offset -= drawW;

        for (float x = offset - drawW; x < sw + drawW; x += drawW) {
            const Rectangle src = { 0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height) };
            const Rectangle dst = { x, 0.0f, drawW, static_cast<float>(sh) };
            DrawTexturePro(tex, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
        }
    };

    drawLayer("bg_layer_0", 0.35f);
    drawLayer("bg_layer_1", 0.75f);
    drawLayer("bg_layer_2", 1.35f);

    // Subtle dark vignette for crisp UI readability
    DrawRectangle(0, 0, sw, sh, Color{ 8, 14, 24, 155 });

    // Gentle floating firefly / spore motes
    for (int i = 0; i < 18; ++i) {
        const float px = std::fmod(i * 137.5f + m_animTime * (10.0f + (i % 5) * 4.0f), static_cast<float>(sw));
        const float py = std::fmod(i * 89.0f + std::sin(m_animTime * 1.4f + i) * 28.0f + sh, static_cast<float>(sh));
        const float pulse = 0.45f + 0.55f * std::sin(m_animTime * 3.0f + i * 1.7f);
        const Color col = (i % 2 == 0) ? Color{ 0, 255, 220, static_cast<unsigned char>(110 * pulse) }
                                       : Color{ 255, 220, 90, static_cast<unsigned char>(100 * pulse) };
        DrawCircleV({ px, py }, 2.2f + (i % 3) * 0.8f, col);
    }
}

void MenuState::DrawLevelCard(const LevelOption& level, Rectangle bounds, bool selected) const {
    const float lift = selected ? -3.0f : 0.0f;
    const Rectangle card = { bounds.x, bounds.y + lift, bounds.width, bounds.height };

    if (selected) {
        const float glow = 0.25f + 0.12f * std::sin(m_animTime * 5.0f);
        DrawRectangleRounded({ card.x - 3.0f, card.y - 3.0f, card.width + 6.0f, card.height + 6.0f },
                             0.18f, 6, Fade(level.accent, glow));
    }

    const Color fill = selected ? Color{ 18, 30, 44, 242 } : Color{ 12, 20, 30, 212 };
    const Color border = selected ? level.accent : Color{ 68, 86, 110, 230 };
    DrawRectangleRounded(card, 0.16f, 6, fill);
    DrawRectangleRoundedLinesEx(card, 0.16f, 6, selected ? 2.6f : 1.4f, border);

    // Accent bar on left edge
    DrawRectangleRounded({ card.x + 6.0f, card.y + 12.0f, 4.0f, card.height - 24.0f }, 0.5f, 4, level.accent);

    DrawText(level.name.c_str(), static_cast<int>(card.x + 18), static_cast<int>(card.y + 14), 16, WHITE);
    DrawText(level.description.c_str(), static_cast<int>(card.x + 18), static_cast<int>(card.y + 42), 11, Color{ 205, 218, 232, 255 });
    DrawText(selected ? "ENTER / CLICK TO PLAY" : "CLICK TO SELECT",
             static_cast<int>(card.x + 18), static_cast<int>(card.y + 66), 10, level.accent);
}

void MenuState::Draw() {
    DrawBackdrop();

    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();

    const char* title = "CANOPY SNAP";
    const int titleW = MeasureText(title, 44);
    DrawText(title, (sw - titleW) / 2 + 2, 42, 44, Color{ 0, 60, 58, 180 });
    DrawText(title, (sw - titleW) / 2, 40, 44, Color{ 0, 255, 220, 255 });

    const char* subtitle = "Momentum jungle platformer — choose your canopy route";
    DrawText(subtitle, (sw - MeasureText(subtitle, 16)) / 2, 92, 16, Color{ 215, 230, 245, 255 });

    const char* navHint = "[WASD / Arrows] Select   |   [Enter / Space / Click] Play   |   [Esc] Quit";
    DrawText(navHint, (sw - MeasureText(navHint, 12)) / 2, 128, 12, Color{ 150, 185, 215, 255 });

    for (int i = 0; i < static_cast<int>(m_levels.size()); ++i) {
        DrawLevelCard(m_levels[i], GetCardRect(i), i == m_selectedLevel);
    }

    const char* controls = "Controls: [Space/W/Up] Jump  |  [Hold Space/LMB] Swing  |  [E/RMB/Shift] Tail Snap  |  [Q/F] Pounce  |  [R] Reset";
    const int cw = MeasureText(controls, 11);
    const int barW = std::min(sw - 36, cw + 36);
    DrawRectangleRounded({ static_cast<float>((sw - barW) / 2), static_cast<float>(sh - 56), static_cast<float>(barW), 34.0f },
                         0.3f, 6, Color{ 12, 18, 28, 220 });
    DrawText(controls, (sw - cw) / 2, sh - 44, 11, Color{ 190, 210, 230, 255 });
}
