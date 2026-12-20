#include "GameStateManager.h"
#include "MenuState.h"
#include "ResourceManager.h"
#include "raylib.h"
#include <algorithm>

int main() {
    constexpr int screenWidth = 960;
    constexpr int screenHeight = 600;

    // Smooth rendering with VSync, 4x MSAA antialiasing, and resizable window support
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(screenWidth, screenHeight, "Canopy Snap");
    SetWindowMinSize(800, 500);
    SetTargetFPS(60);

    // Disable default Escape-to-quit so Escape cleanly returns from gameplay to the menu
    SetExitKey(KEY_NULL);

    ResourceManager::GetInstance().InitializeDefaultAssets();

    GameStateManager stateManager;
    stateManager.ChangeState(std::make_unique<MenuState>());

    while (!WindowShouldClose() && stateManager.IsRunning()) {
        // Clamp dt to prevent tunneling during lag spikes or window drags
        const float dt = std::min(GetFrameTime(), 0.05f);

        stateManager.Update(dt);

        BeginDrawing();
        ClearBackground(Color{ 10, 16, 26, 255 });
        stateManager.Draw();
        EndDrawing();
    }

    ResourceManager::GetInstance().UnloadAll();
    CloseWindow();

    return 0;
}
