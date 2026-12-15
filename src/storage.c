#include "storage.h"

void storage_load(SaveData *out)
{
    /* TODO(M2)：讀取 save.dat，目前一律使用預設值 */
    *out = (SaveData){
        .characters_unlocked = 1u << CHARACTER_A,
        .character_selected = CHARACTER_A,
        .item_selected = ITEM_NONE,
    };
}

bool storage_save(const SaveData *save)
{
    /* TODO(M2) */
    (void)save;
    return false;
}
