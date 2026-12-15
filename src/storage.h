/* 存檔讀寫。不可引用 raylib。 */
#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>

#include "game.h"

/* 檔案不存在或損壞時給預設值，所以一定會填好 out。 */
void storage_load(SaveData *out);

/* 寫入成功時回傳 true。 */
bool storage_save(const SaveData *save);

#endif
