#include <stdint.h>
#include <stdio.h>
#include <time.h>

#include "raylib.h"

#include "audio.h"
#include "game.h"
#include "render.h"
#include "storage.h"

int main(void)
{
    /* 切到執行檔所在位置，之後 assets/ 和 save.dat 都用相對路徑 */
    ChangeDirectory(GetApplicationDirectory());

    SaveData save;
    storage_load(&save);

    static GameState game;
    game_init(&game, (uint32_t)time(NULL), &save);

    if (!render_init()) {
        fprintf(stderr, "Failed to open window\n");
        return 1;
    }
    audio_init();

    /* TODO(M1)：讀取輸入，並以固定 TICK 呼叫 game_update（見 PLAN.md 第 4 節） */
    while (!WindowShouldClose()) {
        audio_update(game_take_events(&game), game.phase);
        render_draw(&game);
    }

    audio_shutdown();
    render_shutdown();
    return 0;
}
