#include "shop.h"

int shop_unlock_meters(const GameState *g, CharacterId id)
{
    switch (id) {
    case CHARACTER_B: return g->settings.unlock_meters_b;
    case CHARACTER_C: return g->settings.unlock_meters_c;
    default:          return 0;
    }
}

bool shop_can_unlock(const GameState *g, CharacterId id)
{
    if (g->progress.characters_unlocked & (1u << id)) return false;
    return g->progress.high_score >= shop_unlock_meters(g, id);
}

void shop_note_unlockable(GameState *g, int old_best)
{
    for (int id = 0; id < CHARACTER_COUNT; id++) {
        int meters = shop_unlock_meters(g, (CharacterId)id);
        if (old_best >= meters) continue;   /* 之前就達到了，已經提示過 */
        if (shop_can_unlock(g, (CharacterId)id)) g->new_unlocks |= 1u << id;
    }
}

void shop_tick(GameState *g, float dt)
{
    for (int id = 0; id < CHARACTER_COUNT; id++) {
        g->unlock_fade[id] -= dt;
        if (g->unlock_fade[id] < 0.0f) g->unlock_fade[id] = 0.0f;
    }
    for (int id = 0; id < ACCESSORY_COUNT; id++) {
        g->buy_fade[id] -= dt;
        if (g->buy_fade[id] < 0.0f) g->buy_fade[id] = 0.0f;
    }
}

void shop_character_update(GameState *g, const GameInput *in)
{
    if (in->menu_up_pressed)
        g->character_cursor = (g->character_cursor + CHARACTER_COUNT - 1) % CHARACTER_COUNT;
    if (in->menu_down_pressed)
        g->character_cursor = (g->character_cursor + 1) % CHARACTER_COUNT;

    if (!in->confirm_pressed) return;

    /* 已解鎖就改用；達到門檻就解鎖（不自動改用，再按一次才改用）；其餘沒有效果 */
    CharacterId id = (CharacterId)g->character_cursor;
    if (g->progress.characters_unlocked & (1u << id)) {
        g->progress.character_selected = id;
    } else if (shop_can_unlock(g, id)) {
        g->progress.characters_unlocked |= 1u << id;
        g->new_unlocks &= ~(1u << id);
        g->unlock_fade[id] = UNLOCK_FADE_SECONDS;
        g->events |= EVENT_UNLOCK;
    } else {
        g->events |= EVENT_DENIED;
    }
}

/* ---------- 造型商店 ---------- */

int shop_accessory_price(AccessoryId id)
{
    switch (id) {
    case ACCESSORY_RED:    return PRICE_BAND_RED;
    case ACCESSORY_YELLOW: return PRICE_BAND_YELLOW;
    case ACCESSORY_PURPLE: return PRICE_BAND_PURPLE;
    case ACCESSORY_BLACK:  return PRICE_BAND_BLACK;
    default:               return 0;
    }
}

bool shop_owns_accessory(const GameState *g, AccessoryId id)
{
    return (g->progress.accessories_unlocked & (1u << id)) != 0;
}

void shop_accessory_update(GameState *g, const GameInput *in)
{
    if (in->menu_up_pressed)
        g->accessory_cursor = (g->accessory_cursor + ACCESSORY_COUNT - 1) % ACCESSORY_COUNT;
    if (in->menu_down_pressed)
        g->accessory_cursor = (g->accessory_cursor + 1) % ACCESSORY_COUNT;

    if (!in->confirm_pressed) return;

    AccessoryId id = (AccessoryId)g->accessory_cursor;
    if (g->progress.accessory_selected == (int)id) {      /* 已戴著：取下 */
        g->progress.accessory_selected = ACCESSORY_NONE;
        return;
    }
    if (!shop_owns_accessory(g, id)) {
        int price = shop_accessory_price(id);
        if (g->progress.coins < price) {
            g->events |= EVENT_DENIED;
            return;
        }
        g->progress.coins -= price;
        g->progress.accessories_unlocked |= 1u << id;
        g->buy_fade[id] = UNLOCK_FADE_SECONDS;
        g->events |= EVENT_PURCHASE;
    }
    g->progress.accessory_selected = (int)id;           /* 買下或已擁有：戴上 */
}
