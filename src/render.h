/* 視窗與畫面。只讀取遊戲狀態，不可修改。 */
#ifndef RENDER_H
#define RENDER_H

#include <stdbool.h>

#include "game.h"

/* 開啟視窗並載入圖片。視窗開不起來時回傳 false。 */
bool render_init(void);

void render_draw(const GameState *g);
void render_shutdown(void);

#endif
