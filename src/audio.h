/* 音效與背景音樂。只依事件播放，不判斷遊戲規則。 */
#ifndef AUDIO_H
#define AUDIO_H

#include "game.h"

/* 沒有音訊裝置時進入無聲模式，其他函式仍可安全呼叫。 */
void audio_init(void);

/* 每個畫面呼叫一次。events 來自 game_take_events。 */
void audio_update(unsigned events, GamePhase phase);

void audio_toggle_mute(void);
void audio_shutdown(void);

#endif
