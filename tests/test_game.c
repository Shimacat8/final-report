/* 邏輯測試，不開視窗，也不連結 raylib。 */
#include <stdio.h>

#include "game.h"
#include "storage.h"

static int checks, failures;

#define CHECK(cond)                                                     \
    do {                                                                \
        checks++;                                                       \
        if (!(cond)) {                                                  \
            failures++;                                                 \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
        }                                                               \
    } while (0)

static void test_init(void)
{
    SaveData save = { .high_score = 123, .coins = 45 };
    GameState g;
    game_init(&g, 0, &save);

    CHECK(g.phase == PHASE_TITLE);
    CHECK(g.player.on_ground);
    CHECK(g.player.y == GROUND_Y);
    CHECK(g.save.high_score == 123);
    CHECK(g.save.coins == 45);
    CHECK(g.rng != 0);
}

static void test_take_events_clears(void)
{
    SaveData save = {0};
    GameState g;
    game_init(&g, 1, &save);

    g.events = EVENT_JUMP | EVENT_COIN;
    CHECK(game_take_events(&g) == (EVENT_JUMP | EVENT_COIN));
    CHECK(game_take_events(&g) == 0);
}

static void test_default_save(void)
{
    SaveData save;
    storage_load(&save);
    CHECK(save.characters_unlocked & (1u << save.character_selected));
    CHECK(save.item_selected == ITEM_NONE);
}

int main(void)
{
    test_init();
    test_take_events_clears();
    test_default_save();

    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
