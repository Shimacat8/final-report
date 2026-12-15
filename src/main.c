#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

#include "raylib.h"

#include "audio.h"
#include "game.h"
#include "render.h"

/* pressed 類用累加：這個畫面若沒有執行邏輯更新，按鍵要留到下一次。 */
static void read_input(GameInput *in)
{
    bool space = IsKeyPressed(KEY_SPACE);
    bool up = IsKeyPressed(KEY_UP);

    in->jump_pressed      |= space || up;
    in->pause_pressed     |= IsKeyPressed(KEY_P);
    in->back_pressed      |= IsKeyPressed(KEY_ESCAPE);
    in->menu_up_pressed   |= up;
    in->menu_down_pressed |= IsKeyPressed(KEY_DOWN);
    in->confirm_pressed   |= space || IsKeyPressed(KEY_ENTER);

    in->jump_held = IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_UP);
    in->duck_held = IsKeyDown(KEY_DOWN);
}

static void clear_pressed(GameInput *in)
{
    *in = (GameInput){ .jump_held = in->jump_held, .duck_held = in->duck_held };
}

int main(void)
{
    /* 切到執行檔所在位置，之後 assets/ 都用相對路徑 */
    ChangeDirectory(GetApplicationDirectory());

    static GameState game;
    game_init(&game, (uint32_t)time(NULL));

    if (!render_init()) {
        fprintf(stderr, "Failed to open window\n");
        return 1;
    }
    SetExitKey(KEY_NULL);   /* ESC 用來返回，不直接關閉視窗 */
    audio_init();

    GameInput input = {0};
    float accumulator = 0.0f;

    while (!WindowShouldClose() && !game.quit_requested) {
        read_input(&input);
        if (IsKeyPressed(KEY_M)) audio_toggle_mute();

        accumulator += fminf(GetFrameTime(), MAX_FRAME_TIME);
        while (accumulator >= TICK) {
            game_update(&game, &input, TICK);
            clear_pressed(&input);
            accumulator -= TICK;
        }

        audio_update(game_take_events(&game), game.phase);
        render_draw(&game);
    }

    audio_shutdown();
    render_shutdown();
    return 0;
}
