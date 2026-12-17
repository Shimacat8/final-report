/* 角色的規則：解鎖、瀏覽與選用。屬於遊戲邏輯，不可引用 raylib。 */
#ifndef SHOP_H
#define SHOP_H

#include "game.h"

/* 由 game_update 在 PHASE_CHARACTER 時呼叫，ESC 由 game_update 處理。 */
void shop_update(GameState *g, const GameInput *in);

/* 解鎖角色要在單局跑到的公尺數，A 為 0。 */
int shop_unlock_meters(CharacterId id);

/* 一局結束時呼叫：最高分達到門檻的角色就解鎖，記在 new_unlocks。 */
void shop_check_unlocks(GameState *g);

#endif
