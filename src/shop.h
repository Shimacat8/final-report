/* 角色畫面的規則：瀏覽、購買與選用角色。屬於遊戲邏輯，不可引用 raylib。 */
#ifndef SHOP_H
#define SHOP_H

#include "game.h"

/* 由 game_update 在 PHASE_CHARACTER 時呼叫，ESC 由 game_update 處理。 */
void shop_update(GameState *g, const GameInput *in);

/* 角色的價格，A 為 0。 */
int shop_price(CharacterId id);

#endif
