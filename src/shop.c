#include "shop.h"

int shop_price(CharacterId id)
{
    switch (id) {
    case CHARACTER_B: return PRICE_CHARACTER_B;
    case CHARACTER_C: return PRICE_CHARACTER_C;
    default:          return 0;
    }
}

void shop_update(GameState *g, const GameInput *in)
{
    if (in->menu_up_pressed)
        g->character_cursor = (g->character_cursor + CHARACTER_COUNT - 1) % CHARACTER_COUNT;
    if (in->menu_down_pressed)
        g->character_cursor = (g->character_cursor + 1) % CHARACTER_COUNT;

    if (!in->confirm_pressed) return;

    /* 已擁有就改用；沒有就購買並直接改用；金幣不足則不扣款 */
    CharacterId id = (CharacterId)g->character_cursor;
    unsigned    bit = 1u << id;
    if (!(g->progress.characters_unlocked & bit)) {
        if (g->progress.coins < shop_price(id)) {
            g->events |= EVENT_DENIED;
            return;
        }
        g->progress.coins -= shop_price(id);
        g->progress.characters_unlocked |= bit;
        g->events |= EVENT_PURCHASE;
    }
    g->progress.character_selected = id;
}
