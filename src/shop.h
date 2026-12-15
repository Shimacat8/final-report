/* 商店規則：購買與選用。屬於遊戲邏輯，不可引用 raylib。 */
#ifndef SHOP_H
#define SHOP_H

#include "game.h"

/* 由 game_update 在 PHASE_SHOP 時呼叫。 */
void shop_update(GameState *g, const GameInput *in);

#endif
