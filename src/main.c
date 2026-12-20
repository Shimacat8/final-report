#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

#include "raylib.h"

#include "audio.h"
#include "game.h"
#include "render.h"
#include "save.h"
#include "settings.h"

#ifdef _WIN32
/* windows.h 與 raylib.h 的名稱會衝突，所以只宣告需要的這一個函式 */
__declspec(dllimport) int __stdcall ImmDisableIME(unsigned long thread_id);
#endif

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
    in->wall_pressed      |= IsKeyPressed(WALL_KEY);  /* 字母鍵的代碼就是大寫字母的 ASCII 碼 */
    in->reset_pressed     |= IsKeyPressed(RESET_KEY);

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

    /* 遊戲資料夾裡的 settings.txt：沒有就建立一份預設的，方便玩家用記事本修改 */
    if (!settings_load(SETTINGS_FILE, &game.settings)) settings_store(SETTINGS_FILE, &game.settings);

    /* 讀回上次的進度。之後進度一有變化就寫入，但遊戲進行中不寫（金幣一直在變），
       等這一局結束或暫停時才寫 */
    const char *save_file = save_path();
    save_load(save_file, &game.progress);
    Progress saved = game.progress;

#ifdef _WIN32
    /* 中文輸入法會攔下空白鍵與字母鍵，遊戲不需要打字，所以停用（只影響本程式）。
       必須在建立視窗之前呼叫。 */
    ImmDisableIME(0);
#endif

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
        if (IsKeyPressed(FULLSCREEN_KEY)) render_toggle_fullscreen();

        accumulator += fminf(GetFrameTime(), MAX_FRAME_TIME);
        while (accumulator >= TICK) {
            game_update(&game, &input, TICK);
            clear_pressed(&input);
            accumulator -= TICK;
        }

        if (game.phase != PHASE_PLAYING && !save_same(&game.progress, &saved)) {
            save_store(save_file, &game.progress);
            saved = game.progress;      /* 寫入失敗也不重試，等下一次變化，避免每一幀都寫 */
        }

        audio_update(game_take_events(&game), game.phase);
        render_draw(&game);
    }

    /* 遊戲中直接關掉視窗也算一局結束 */
    game_close(&game);
    if (!save_same(&game.progress, &saved)) save_store(save_file, &game.progress);

    audio_shutdown();
    render_shutdown();
    return 0;
}
