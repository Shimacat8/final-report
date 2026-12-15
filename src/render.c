#include "render.h"

#include "raylib.h"

bool render_init(void)
{
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Runner");
    if (!IsWindowReady()) return false;
    SetTargetFPS(60);
    return true;
}

void render_draw(const GameState *g)
{
    /* TODO(M1)：方塊版畫面 */
    (void)g;
    BeginDrawing();
    ClearBackground(RAYWHITE);
    DrawText("Runner", 60, 60, 60, DARKGRAY);
    DrawText("M0 skeleton - press ESC to quit", 60, 140, 30, GRAY);
    EndDrawing();
}

void render_shutdown(void)
{
    CloseWindow();
}
