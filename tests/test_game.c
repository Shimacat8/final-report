/* 邏輯測試，不開視窗，也不連結 raylib。 */
#include <stdio.h>

#include "game.h"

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
    GameState g;
    game_init(&g, 0);

    CHECK(g.phase == PHASE_TITLE);
    CHECK(g.player.on_ground);
    CHECK(g.player.y == GROUND_Y);
    CHECK(g.progress.high_score == 0);
    CHECK(g.progress.coins == 0);
    CHECK(g.progress.item_selected == ITEM_NONE);
    CHECK(g.progress.characters_unlocked & (1u << g.progress.character_selected));
    CHECK(g.rng != 0);
}

static void test_take_events_clears(void)
{
    GameState g;
    game_init(&g, 1);

    g.events = EVENT_JUMP | EVENT_COIN;
    CHECK(game_take_events(&g) == (EVENT_JUMP | EVENT_COIN));
    CHECK(game_take_events(&g) == 0);
}

int main(void)
{
    test_init();
    test_take_events_clears();

    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
