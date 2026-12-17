#include "shop.h"

void shop_update(GameState *g, const GameInput *in)
{
    if (in->menu_up_pressed)
        g->character_cursor = (g->character_cursor + CHARACTER_COUNT - 1) % CHARACTER_COUNT;
    if (in->menu_down_pressed)
        g->character_cursor = (g->character_cursor + 1) % CHARACTER_COUNT;

    /* TODO(M2)：確認鍵購買或選用 character_cursor 指到的角色 */
}
