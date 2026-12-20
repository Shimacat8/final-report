/* 存檔：把 Progress 寫成文字檔，下次開啟遊戲時讀回來。不引用 raylib，可以單獨測試。
 *
 * 格式：第一行是 "RUNNER_SAVE 版本號"，之後每行一個「名稱 數值」。
 * 讀不懂的行略過，缺少的值用預設值，所以加欄位時舊存檔還能讀。 */
#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>

#include "game.h"

#define SAVE_VERSION 1

/* 存檔的位置：%APPDATA%\Runner\save.txt，資料夾不存在就建立。
 * 找不到 APPDATA 時改用目前資料夾的 save.txt。回傳的字串一直有效。 */
const char *save_path(void);

/* 讀取存檔。檔案不存在或第一行不對時回傳 false，*p 設為全新的進度。
 * 讀到的值會經過 save_fix，一定合理。 */
bool save_load(const char *path, Progress *p);

/* 寫入存檔：先寫到 path.tmp，寫完再取代舊檔，寫到一半中斷也不會弄壞舊存檔。 */
bool save_store(const char *path, const Progress *p);

/* 修正不合理的值：負數歸零、不存在的角色與配件去掉、A 一定已解鎖、
 * 選用的角色與戴著的配件必須已擁有。 */
void save_fix(Progress *p);

/* 兩份進度是否相同，用來判斷要不要寫入 */
bool save_same(const Progress *a, const Progress *b);

#endif
