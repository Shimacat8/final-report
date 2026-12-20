/* 遊戲邏輯。不可引用 raylib，也不畫圖、不播音、不讀寫檔案。 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

#include "config.h"

typedef enum {
    PHASE_MENU,         /* 主畫面 */
    PHASE_CHARACTER,    /* 角色畫面：預覽、解鎖、選用 */
    PHASE_SHOP,         /* 造型商店：買配件、戴上、取下 */
    PHASE_HELP,         /* 操作說明 */
    PHASE_PLAYING,
    PHASE_PAUSED,
    PHASE_GAME_OVER
} GamePhase;

/* 主畫面選項，依顯示順序 */
typedef enum { MENU_START, MENU_CHARACTER, MENU_SHOP, MENU_HELP, MENU_QUIT, MENU_COUNT } MenuItem;

typedef struct {
    bool jump_pressed;      /* pressed：這一刻剛按下 */
    bool jump_held;         /* held：持續按著 */
    bool duck_held;
    bool pause_pressed;
    bool back_pressed;      /* 返回上一層；遊戲中為暫停 */
    bool menu_up_pressed;
    bool menu_down_pressed;
    bool confirm_pressed;
    bool wall_pressed;      /* 破牆鍵 WALL_KEY */
    bool reset_pressed;     /* 重設進度鍵 RESET_KEY，只在操作說明頁有用 */
} GameInput;

/* 事件用位元旗標，可同時發生多個 */
enum {
    EVENT_JUMP      = 1 << 0,
    EVENT_LAND      = 1 << 1,
    EVENT_MILESTONE = 1 << 2,
    EVENT_DEATH     = 1 << 3,
    EVENT_COIN      = 1 << 4,
    EVENT_SHIELD    = 1 << 5,   /* 護盾擋下一次碰撞 */
    EVENT_PURCHASE  = 1 << 6,   /* 買了配件 */
    EVENT_DENIED    = 1 << 7,   /* 金幣不足，或角色還沒達到解鎖門檻 */
    EVENT_WALL_BREAK = 1 << 8,  /* 破牆 */
    EVENT_ITEM      = 1 << 9,   /* 撿到地圖道具 */
    EVENT_SKILL     = 1 << 10,  /* 能量集滿，自動發動角色技能 */
    EVENT_UNLOCK    = 1 << 11,  /* 在角色畫面按下解鎖 */
    EVENT_KNOCK     = 1 << 12,  /* C 衝刺時撞飛障礙 */
    EVENT_SHATTER   = 1 << 13,  /* 障礙變成金幣，炸成粒子 */
    EVENT_RESET     = 1 << 14   /* 在操作說明頁重設了進度 */
};

typedef enum { CHARACTER_A, CHARACTER_B, CHARACTER_C, CHARACTER_COUNT } CharacterId;

/* 頭部配件，所有角色共用。方塊版是純色頭帶 */
typedef enum {
    ACCESSORY_RED,
    ACCESSORY_YELLOW,
    ACCESSORY_PURPLE,
    ACCESSORY_BLACK,
    ACCESSORY_COUNT
} AccessoryId;

#define ACCESSORY_NONE  (-1)    /* 沒戴配件 */

/* 重玩時保留的資料，由 save.c 存檔，下次開啟遊戲時讀回來。 */
typedef struct {
    int         high_score;             /* 公尺 */
    int         coins;
    unsigned    characters_unlocked;    /* 第 n 個位元代表 CharacterId n */
    CharacterId character_selected;
    unsigned    accessories_unlocked;   /* 已買的配件，第 n 個位元代表 AccessoryId n */
    int         accessory_selected;     /* 戴著的配件 AccessoryId，ACCESSORY_NONE 表示沒戴 */
} Progress;

/* 可以在 settings.txt 調整的數值，預設值是 config.h 的同名巨集。由 main.c 讀檔後放進 GameState。 */
typedef struct {
    int   unlock_meters_b;      /* UNLOCK_METERS_B */
    int   unlock_meters_c;      /* UNLOCK_METERS_C */
    int   skill_energy_meters;  /* SKILL_ENERGY_METERS */
    int   wall_min_meters;      /* WALL_MIN_METERS */
    float wall_chance;          /* WALL_CHANCE */
} Settings;

typedef struct {
    float y;            /* 腳底的 Y 座標 */
    float vy;           /* 向下為正 */
    bool  on_ground;    /* 站在地面或上層道路 */
    bool  ducking;

    /* 起跳、落地動畫用，邏輯本身不會讀。開局時兩個時間都是 PLAYER_ANIM_IDLE，不會播動畫 */
    float jump_time;    /* 上次起跳後經過的秒數，最多 PLAYER_ANIM_IDLE */
    float jump_y;       /* 起跳時腳底的 Y 座標 */
    float land_time;    /* 上次落地後經過的秒數，最多 PLAYER_ANIM_IDLE */
    float land_y;       /* 落地時腳底的 Y 座標 */
    float land_speed;   /* 落地前一刻的下落速度，px/s，越快壓得越扁 */
} Player;

typedef enum {
    OBSTACLE_SMALL,
    OBSTACLE_LARGE,
    OBSTACLE_FLYING,
    OBSTACLE_HANGING,
    OBSTACLE_SPIKE,
    OBSTACLE_BAR,
    OBSTACLE_TRAP_BELOW,        /* 從地下刺出，要跳 */
    OBSTACLE_TRAP_ABOVE,        /* 從上方刺出，要蹲 */
    OBSTACLE_WALL,              /* 要按鍵破牆 */
    OBSTACLE_TYPE_COUNT
} ObstacleType;

typedef struct {
    bool         active;
    ObstacleType type;
    int          count;         /* 一組有幾個 */
    float        x, y, w, h;    /* 整組的左上角與大小 */
    float        hidden;        /* 陷阱用：1 完全藏著，0 完全刺出；其他障礙固定為 0 */
    float        floor_y;       /* 所在路面的 Y 座標：GROUND_Y 或上層道路 */
    bool         knocked;       /* 被 C 的衝刺撞飛，不再碰撞，飛出畫面就消失 */
    float        vx, vy;        /* 撞飛時的速度（畫面座標，不跟著捲動），px/s */
    float        angle;         /* 撞飛時的旋轉角度，度 */
    float        spin;          /* 旋轉速度，度/s */
    bool         shattered;     /* 變成金幣，正在炸成粒子散開，不再碰撞，SHATTER_SECONDS 後消失 */
    float        shatter_time;  /* 炸開後經過的秒數 */
} Obstacle;

/* 上層道路的一段路面。實心，從下層往上跳會頂到底部。
 * 道路中間的洞，就是前後兩段路面之間的空隙。 */
typedef struct {
    bool  active;
    float x, y, w;              /* 左端、路面高度、長度 */
} Road;

typedef struct {
    bool  active;
    float x, y;                 /* 中心點 */
    bool  pulled;               /* 被磁鐵吸起，飛向玩家中；磁鐵結束後也會飛完 */
} Coin;

typedef enum { ITEM_MAGNET, ITEM_SHIELD, ITEM_TYPE_COUNT } ItemType;

/* 地圖上的道具，大小為 ITEM_SIZE */
typedef struct {
    bool     active;
    ItemType type;
    float    x, y;              /* 中心點 */
} Item;

typedef struct {
    float x, y, w, h;           /* 左上角與大小 */
} Box;

typedef struct {
    GamePhase phase;
    float     phase_time;       /* 進入目前畫面後經過的秒數 */

    Player    player;
    Obstacle  obstacles[MAX_OBSTACLES];
    Road      roads[MAX_ROADS];
    Coin      coins[MAX_COINS];
    Item      items[MAX_ITEMS];

    float     speed;            /* px/s */
    float     distance;         /* px */
    int       score;            /* 本局距離，公尺 */
    int       run_coins;        /* 本局撿到的金幣 */
    bool      new_record;       /* 本局是否刷新最高分，結束畫面用 */
    unsigned  new_unlocks;      /* 本局剛達到門檻、可以去解鎖的角色，第 n 個位元代表 CharacterId n，結束畫面用 */
    float     spawn_distance;   /* 再前進多少 px 生成下一組障礙 */

    float     next_item_distance;   /* distance 到這個值時生成下一個道具，px */
    float     magnet_time;      /* 磁鐵剩餘秒數，0 表示沒有 */
    float     magnet_trail;     /* 磁鐵期間地面鋪金幣：再前進多少 px 放下一枚 */
    bool      shield_ready;     /* 身上有護盾 */
    float     shield_time;      /* 撿到護盾後泡泡彈入動畫的剩餘秒數 */
    float     invincible_time;  /* 剩餘無敵秒數 */

    float     skill_energy;     /* 0 到 1，集滿就自動發動技能。角色 A 一直是 0 */
    float     skill_time;       /* 技能剩餘秒數，0 表示沒有發動 */

    Progress  progress;
    Settings  settings;
    int       menu_cursor;      /* MenuItem */
    int       character_cursor; /* 角色畫面目前預覽的角色，CharacterId */
    float     unlock_fade[CHARACTER_COUNT];  /* 剛解鎖的角色，遮罩和鎖還要多少秒淡出完 */
    int       accessory_cursor; /* 造型商店目前預覽的配件，AccessoryId */
    float     buy_fade[ACCESSORY_COUNT];  /* 剛買下的配件，列表的遮罩還要多少秒淡出完 */
    bool      reset_armed;      /* 操作說明頁按了一次重設鍵，正在等確認 */
    float     reset_notice;     /* 剛重設完，「Progress reset」提示還要顯示多少秒 */
    bool      quit_requested;   /* 玩家選了結束遊戲，由 main.c 關閉視窗 */
    uint32_t  rng;              /* 亂數狀態，相同種子會得到相同結果 */
    unsigned  events;
} GameState;

/* 程式啟動時呼叫一次，停在主畫面。seed 可為任意值。 */
void game_init(GameState *g, uint32_t seed);

/* config.h 的預設值。game_init 會先用這些，main.c 再換成 settings.txt 的值。 */
Settings game_default_settings(void);

/* 全新的進度：只有角色 A、沒有金幣與配件。重設進度和讀不到存檔時用。 */
Progress game_new_progress(void);

/* 關閉遊戲前呼叫：遊戲進行中或暫停時，當作這一局結束，更新最高分。 */
void game_close(GameState *g);

/* 推進一步，dt 固定傳入 TICK。 */
void game_update(GameState *g, const GameInput *in, float dt);

/* 取出累積的事件並清空。 */
unsigned game_take_events(GameState *g);

/* 玩家外觀的範圍，隨站立或蹲下改變。碰撞框會再內縮 HITBOX_INSET。 */
Box game_player_box(const GameState *g);

/* 障礙目前露出的範圍。陷阱刺出途中會比 Obstacle 的 w、h 小，藏著時高度為 0。 */
Box game_obstacle_box(const Obstacle *o);

/* 障礙還會不會撞到人：被撞飛或正在炸開的不會。 */
bool game_obstacle_solid(const Obstacle *o);

/* 道具的範圍 */
Box game_item_box(const Item *item);

/* 牆壁是否可以打破：出現在畫面上之後，到撞上之前。被撞飛的不算。 */
bool game_wall_armed(const GameState *g, const Obstacle *o);

/* 角色技能的持續秒數，沒有技能（A）時為 0。能量條顯示剩餘時間用。 */
float game_skill_seconds(CharacterId id);

/* 是否正在發動技能 */
bool game_skill_active(const GameState *g);

/* C 是否正在衝刺：無敵、不能操作 */
bool game_dashing(const GameState *g);

/* C 衝刺時前方的防護罩：高度 y 處圓弧前緣的 x。圓弧是半個橢圓，
 * 上下兩端接到畫面頂端與地面（在角色中心的正上方與正下方），中間最突出 DASH_SHIELD_REACH。 */
float game_dash_shield_x(float y);

#endif
