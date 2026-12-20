/* 角色畫面與造型商店的規則。屬於遊戲邏輯，不可引用 raylib。 */
#ifndef SHOP_H
#define SHOP_H

#include "game.h"

/* 由 game_update 在 PHASE_CHARACTER 時呼叫，ESC 由 game_update 處理。 */
void shop_character_update(GameState *g, const GameInput *in);

/* 解鎖角色要在單局跑到的公尺數，A 為 0。 */
int shop_unlock_meters(const GameState *g, CharacterId id);

/* 還沒解鎖、但最高分已達到門檻，在角色畫面按 Enter 就能解鎖。 */
bool shop_can_unlock(const GameState *g, CharacterId id);

/* 一局結束、最高分更新後呼叫：old_best 是這局之前的最高分。
   本局才達到門檻、還沒解鎖的角色記在 new_unlocks；不會自動解鎖。 */
void shop_note_unlockable(GameState *g, int old_best);

/* 由 game_update 在 PHASE_CHARACTER、PHASE_SHOP 時每格呼叫，讓解鎖和購買的淡出效果倒數。 */
void shop_tick(GameState *g, float dt);

/* ---------- 造型商店 ---------- */

/* 由 game_update 在 PHASE_SHOP 時呼叫，ESC 由 game_update 處理。
   Enter：沒有就買下並戴上，金幣不足時不扣款；已擁有就戴上；已戴著就取下。 */
void shop_accessory_update(GameState *g, const GameInput *in);

/* 配件的價格，金幣 */
int shop_accessory_price(AccessoryId id);

/* 是否已經買了這個配件 */
bool shop_owns_accessory(const GameState *g, AccessoryId id);

#endif
