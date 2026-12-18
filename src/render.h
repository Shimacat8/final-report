/* 視窗與畫面。只讀取遊戲狀態，不可修改。 */
#ifndef RENDER_H
#define RENDER_H

#include <stdbool.h>

#include "game.h"

/* 開啟視窗並載入圖片。視窗開不起來時回傳 false。 */
bool render_init(void);

/* 先畫在 1920×1080 的畫布上，再等比例縮放到視窗，比例不符時留黑邊。 */
void render_draw(const GameState *g);

/* 切換全螢幕（無邊框視窗，蓋滿螢幕，不改螢幕解析度）。 */
void render_toggle_fullscreen(void);

void render_shutdown(void);

#endif
