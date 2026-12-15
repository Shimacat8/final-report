/* 所有可調數值。px 都是邏輯座標（960×540），不是螢幕像素。 */
#ifndef CONFIG_H
#define CONFIG_H

/* 畫面 */
#define LOGIC_WIDTH     960
#define LOGIC_HEIGHT    540
#define RENDER_SCALE    2       /* 繪製畫面為 1920×1080 */
#define WINDOW_WIDTH    1280
#define WINDOW_HEIGHT   720

/* 時間 */
#define TICK            (1.0f / 60.0f)  /* 每次邏輯更新的秒數 */
#define MAX_FRAME_TIME  0.25f

/* 玩家 */
#define GROUND_Y        440.0f
#define PLAYER_X        120.0f
#define PLAYER_STAND_W  44.0f
#define PLAYER_STAND_H  48.0f
#define PLAYER_DUCK_W   56.0f
#define PLAYER_DUCK_H   28.0f
#define GRAVITY         2800.0f
#define JUMP_SPEED      900.0f

/* 速度與分數 */
#define SPEED_START         360.0f
#define SPEED_GAIN          6.0f    /* 每秒增加 */
#define SPEED_MAX           900.0f
#define PX_PER_METER        40.0f
#define MILESTONE_METERS    100
#define RESTART_DELAY       0.5f    /* 結束後多久才接受重玩 */

/* 障礙 */
#define MAX_OBSTACLES           16
#define SMALL_W                 24.0f
#define SMALL_H                 48.0f
#define LARGE_W                 36.0f
#define LARGE_H                 70.0f
#define FLYING_W                46.0f
#define FLYING_H                32.0f
#define LARGE_TRIPLE_MIN_SPEED  500.0f  /* 超過此速度才會有大型 3 個一組 */
#define FLYING_MIN_METERS       300
#define GAP_SECONDS             0.9f    /* 最小間距 = 速度 × 此秒數 */
#define GAP_RANDOM_MAX          1.6f    /* 實際間距最多為最小值的幾倍 */

/* 金幣 */
#define MAX_COINS           32
#define COIN_GROUP_CHANCE   0.4f
#define COIN_GROUP_MIN      3
#define COIN_GROUP_MAX      5

/* 道具與價格 */
#define MAGNET_RADIUS       150.0f
#define SHIELD_INVINCIBLE   1.0f    /* 護盾擋下碰撞後的無敵秒數 */
#define PRICE_MAGNET        150
#define PRICE_SHIELD        300
#define PRICE_CHARACTER_B   200
#define PRICE_CHARACTER_C   500

#endif
