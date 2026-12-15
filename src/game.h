/* 遊戲邏輯。不可引用 raylib，也不畫圖、不播音、不讀寫檔案。 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

#include "config.h"

typedef enum {
    PHASE_TITLE,
    PHASE_SHOP,
    PHASE_PLAYING,
    PHASE_PAUSED,
    PHASE_GAME_OVER
} GamePhase;

typedef struct {
    bool jump_pressed;      /* pressed：這一刻剛按下 */
    bool jump_held;         /* held：持續按著 */
    bool duck_held;
    bool pause_pressed;
    bool shop_pressed;      /* 進出商店 */
    bool menu_up_pressed;
    bool menu_down_pressed;
    bool confirm_pressed;
} GameInput;

/* 事件用位元旗標，可同時發生多個 */
enum {
    EVENT_JUMP      = 1 << 0,
    EVENT_LAND      = 1 << 1,
    EVENT_MILESTONE = 1 << 2,
    EVENT_DEATH     = 1 << 3,
    EVENT_COIN      = 1 << 4,
    EVENT_SHIELD    = 1 << 5,   /* 護盾擋下一次碰撞 */
    EVENT_PURCHASE  = 1 << 6,
    EVENT_DENIED    = 1 << 7,   /* 金幣不足 */
    EVENT_SAVE      = 1 << 8    /* 存檔內容有變，由 main.c 寫檔 */
};

typedef enum { ITEM_NONE, ITEM_MAGNET, ITEM_SHIELD, ITEM_COUNT } ItemId;

typedef enum { CHARACTER_A, CHARACTER_B, CHARACTER_C, CHARACTER_COUNT } CharacterId;

/* 跨局保留的資料，也是存檔內容 */
typedef struct {
    int         high_score;             /* 公尺 */
    int         coins;
    unsigned    items_unlocked;         /* 第 n 個位元代表 ItemId n */
    unsigned    characters_unlocked;    /* 第 n 個位元代表 CharacterId n */
    ItemId      item_selected;
    CharacterId character_selected;
} SaveData;

typedef struct {
    float y;            /* 腳底的 Y 座標，站在地面時為 GROUND_Y */
    float vy;           /* 向下為正 */
    bool  on_ground;
    bool  ducking;
} Player;

typedef enum { OBSTACLE_SMALL, OBSTACLE_LARGE, OBSTACLE_FLYING } ObstacleType;

typedef struct {
    bool         active;
    ObstacleType type;
    int          count;         /* 一組有幾個 */
    float        x, y, w, h;    /* 整組的左上角與大小 */
} Obstacle;

typedef struct {
    bool  active;
    float x, y;                 /* 中心點 */
} Coin;

typedef struct {
    GamePhase phase;
    float     phase_time;       /* 進入目前畫面後經過的秒數 */

    Player    player;
    Obstacle  obstacles[MAX_OBSTACLES];
    Coin      coins[MAX_COINS];

    float     speed;            /* px/s */
    float     distance;         /* px */
    int       score;            /* 本局距離，公尺 */
    int       run_coins;        /* 本局撿到的金幣 */

    bool      shield_ready;
    float     invincible_time;  /* 剩餘無敵秒數 */

    SaveData  save;
    int       shop_cursor;
    uint32_t  rng;              /* 亂數狀態，相同種子會得到相同結果 */
    unsigned  events;
} GameState;

/* 初始化並停在標題畫面。seed 可為任意值。 */
void game_init(GameState *g, uint32_t seed, const SaveData *save);

/* 推進一步，dt 固定傳入 TICK。 */
void game_update(GameState *g, const GameInput *in, float dt);

/* 取出累積的事件並清空。 */
unsigned game_take_events(GameState *g);

#endif
