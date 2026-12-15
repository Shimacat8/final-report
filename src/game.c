#include "game.h"

void game_init(GameState *g, uint32_t seed)
{
    *g = (GameState){0};
    g->phase = PHASE_TITLE;
    g->player.y = GROUND_Y;
    g->player.on_ground = true;
    g->speed = SPEED_START;
    g->progress.characters_unlocked = 1u << CHARACTER_A;
    g->rng = seed != 0 ? seed : 1;  /* xorshift 的狀態不能是 0 */
}

void game_update(GameState *g, const GameInput *in, float dt)
{
    /* TODO(M1) */
    (void)g;
    (void)in;
    (void)dt;
}

unsigned game_take_events(GameState *g)
{
    unsigned events = g->events;
    g->events = 0;
    return events;
}
