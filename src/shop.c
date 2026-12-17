#include "shop.h"

int shop_unlock_meters(CharacterId id)
{
    switch (id) {
    case CHARACTER_B: return UNLOCK_METERS_B;
    case CHARACTER_C: return UNLOCK_METERS_C;
    default:          return 0;
    }
}

void shop_check_unlocks(GameState *g)
{
    for (int id = 0; id < CHARACTER_COUNT; id++) {
        unsigned bit = 1u << id;
        if (g->progress.characters_unlocked & bit) continue;
        if (g->progress.high_score < shop_unlock_meters((CharacterId)id)) continue;
        g->progress.characters_unlocked |= bit;
        g->new_unlocks |= bit;
        g->events |= EVENT_UNLOCK;
    }
}

void shop_update(GameState *g, const GameInput *in)
{
    if (in->menu_up_pressed)
        g->character_cursor = (g->character_cursor + CHARACTER_COUNT - 1) % CHARACTER_COUNT;
    if (in->menu_down_pressed)
        g->character_cursor = (g->character_cursor + 1) % CHARACTER_COUNT;

    if (!in->confirm_pressed) return;

    /* 已解鎖就改用；未解鎖沒有效果 */
    CharacterId id = (CharacterId)g->character_cursor;
    if (!(g->progress.characters_unlocked & (1u << id))) {
        g->events |= EVENT_DENIED;
        return;
    }
    g->progress.character_selected = id;
}
