/* 設定檔：遊戲資料夾裡的 settings.txt，用記事本就能修改，改完重開遊戲生效。
 * 不引用 raylib，可以單獨測試。
 *
 * 格式：每行一個「名稱 數值」，# 開頭的是說明。讀不懂的行略過，缺少的值用預設值。 */
#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>

#include "game.h"

#define SETTINGS_FILE "settings.txt"

/* 讀取設定檔。檔案不存在時回傳 false，*s 為預設值。讀到的值會經過 settings_fix。 */
bool settings_load(const char *path, Settings *s);

/* 寫出設定檔，每一項附上說明。沒有設定檔時用來建立一份預設的。 */
bool settings_store(const char *path, const Settings *s);

/* 超出範圍的值改成最接近的合理值：距離 0 到 100000 公尺（技能至少 50 公尺），機率 0 到 1 */
void settings_fix(Settings *s);

#endif
