/* 所有可調數值。px 都是邏輯座標（960×540），不是螢幕像素。 */
#ifndef CONFIG_H
#define CONFIG_H

/* 畫面 */
#define LOGIC_WIDTH     960
#define LOGIC_HEIGHT    540
#define RENDER_SCALE    2       /* 繪製畫面為 1920×1080 */
#define RENDER_WIDTH    (LOGIC_WIDTH * RENDER_SCALE)
#define RENDER_HEIGHT   (LOGIC_HEIGHT * RENDER_SCALE)
#define WINDOW_WIDTH    1280    /* 視窗的預設大小，可以拖曳調整 */
#define WINDOW_HEIGHT   720
#define WINDOW_MIN_WIDTH  480   /* 視窗最小可以縮到多小 */
#define WINDOW_MIN_HEIGHT 270
#define FULLSCREEN_KEY  KEY_F11 /* 切換全螢幕 */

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
#define PLAYER_ANIM_IDLE 1.0f   /* 起跳、落地的計時最多累積到這裡，比所有動畫都長 */
#define GRAVITY         2800.0f
#define JUMP_SPEED      900.0f
#define FAST_FALL_SPEED 1000.0f /* 空中按住蹲下時的最低下墜速度 */
#define HITBOX_INSET    4.0f    /* 碰撞框每邊比外觀內縮多少 */

/* 速度與分數 */
#define SPEED_START         360.0f
#define SPEED_GAIN          6.0f    /* 每秒增加 */
#define SPEED_MAX           1100.0f /* 約 123 秒、2250 公尺達到 */
#define PX_PER_METER        40.0f
#define MILESTONE_METERS    100
#define RESTART_DELAY       0.3f    /* 結束後多久才接受按鍵，提示文字也在此時出現 */

/* 障礙 */
#define MAX_OBSTACLES           48
#define SMALL_W                 24.0f
#define SMALL_H                 48.0f
#define LARGE_W                 36.0f
#define LARGE_H                 70.0f
#define FLYING_W                46.0f
#define FLYING_H                32.0f
#define LARGE_TRIPLE_MIN_SPEED  500.0f  /* 超過此速度才會有大型 3 個一組 */
#define VARIETY_MIN_METERS      100     /* 之前只有地面障礙，之後只能跳、只能蹲、都可以三類各佔三分之一 */
/* 飛行障礙底部離地高度 */
#define FLYING_LOW              10.0f   /* 要跳 */
#define FLYING_MID              36.0f   /* 可蹲可跳 */
/* 吊掛障礙：底部離地 FLYING_MID，只能蹲下。一般地面與上層的從畫面頂端垂下，跳不過去 */
#define HANGING_W               40.0f
/* 只能蹲的障礙可連續出現，玩家要一直蹲著通過 */
#define DUCK_RUN_MAX            3       /* 一串 1 到幾個 */
#define DUCK_RUN_SPACED_CHANCE  0.5f    /* 空隙型的機率，其餘為緊密型 */
#define DUCK_RUN_TIGHT_SECONDS  0.1f    /* 緊密型的間隔 */
#define DUCK_RUN_STAND_SECONDS  0.45f   /* 空隙型：間隔 = 玩家寬度 + 速度 × 此秒數，夠站起來再蹲下 */
#define STAND_COIN_HEIGHT       44.0f   /* 空隙中金幣的離地高度，蹲著碰不到 */
#define STAND_COIN_SPACING      30.0f
/* 尖刺：只出現在道路下層，夠矮，頂到頭也跳得過 */
#define SPIKE_W                 24.0f
#define SPIKE_H                 16.0f
#define SPIKE_HOLE_SECONDS      0.4f    /* 尖刺與後方的洞至少隔多久，避免一跳就跳上上層 */
/* 浮空橫桿：只出現在道路下層，可蹲可跳 */
#define BAR_W                   20.0f
#define BAR_H                   6.0f
#define BAR_BOTTOM              30.0f   /* 底部離地高度 */
/* 大尖刺陷阱：只出現在一般地面，先用金幣軌跡預告，靠近才從地下或上方刺出 */
#define TRAP_MIN_METERS         200
#define TRAP_CHANCE             0.15f
#define TRAP_W                  60.0f
#define TRAP_H                  80.0f   /* 從地下刺出的高度 */
#define TRAP_REVEAL_SECONDS     0.6f    /* 抵達前多久開始刺出，要早於起跳時機（約 0.32 秒） */
#define TRAP_THRUST_SECONDS     0.15f   /* 刺出動畫的長度 */
#define TRAP_COINS              7       /* 預告用的金幣數，連續出現時會依長度增加 */
#define TRAP_COIN_SECONDS       0.08f   /* 相鄰金幣相隔幾秒的路程 */
#define TRAP_ABOVE_SPACED_CHANCE 0.4f   /* 從上方刺出時，直接連三個空隙型的機率；加上隨機抽到的，約占陷阱的 1/4 */

/* 牆壁：從畫面頂端到地面，跳不過也蹲不過，出現在畫面上後按 WALL_KEY 就能破牆。
 * 只在一般地面出現，不計入三類障礙的比例。 */
#define WALL_MIN_METERS         250     /* 預設值，settings.txt 可以改 */
#define WALL_CHANCE             0.1f    /* 不是道路與陷阱時，改成牆壁的機率。預設值，settings.txt 可以改 */
#define WALL_W                  48.0f
#define WALL_KEY                'F'     /* 只能用大寫字母，main.c 直接當成 raylib 的按鍵代碼 */
#define FIRST_SPAWN_DISTANCE    200.0f  /* 開局多留的空地 */
#define GAP_SECONDS             0.82f   /* 最小間距 = 速度 × 此秒數 */
#define GAP_RANDOM_MAX          1.5f    /* 實際間距最多為最小值的幾倍 */

/* 上層道路：兩層都有要跳和要蹲的障礙，金幣隨機出現在其中一層或兩層 */
#define MAX_ROADS               8       /* 路面段數，有洞的道路會分成多段 */
#define ROAD_MIN_METERS         150
#define ROAD_CHANCE             0.25f   /* 每次生成時，出現道路而非一般障礙的機率 */
#define ROAD_HEIGHT             130.0f  /* 路面離地高度，必須低於跳躍高度（約 145） */
#define ROAD_THICKNESS          18.0f
#define ROAD_LEDGE              90.0f   /* 碰到入口時，腳離地超過此高度就站上路面，否則進下層 */
#define ROAD_OBSTACLES_MIN      2       /* 上層障礙組數 */
#define ROAD_OBSTACLES_MAX      4
#define ROAD_ENTRY_SECONDS      1.3f    /* 入口到上層第一組障礙 */
#define ROAD_EXIT_SECONDS       1.2f    /* 道路結束到下一組地面障礙，含落地時間 */
#define ROAD_HOLE_CHANCE        0.35f   /* 一條道路有洞的機率 */
#define ROAD_HOLES_MAX          3       /* 有洞時，1 到幾個 */
#define ROAD_HOLE_SECONDS       0.25f   /* 洞的寬度 = 玩家寬度 + 速度 × 此秒數，要夠掉到下層 */
#define ROAD_HOLE_SAFE_SECONDS  0.8f    /* 洞之後多久內，下層不放障礙 */

/* 金幣 */
#define MAX_COINS           160     /* 磁鐵期間地面鋪滿金幣，要多留一些 */
#define COIN_GROUP_CHANCE   0.4f
#define COIN_GROUP_MIN      3
#define COIN_GROUP_MAX      5
#define COIN_ARC_CHANCE     0.5f    /* 排成跳躍弧線的機率，其餘排在地面 */
#define COIN_RADIUS         10.0f
#define COIN_SPACING        36.0f

/* 地圖道具（M2）：每隔一段距離出現磁鐵或護盾 */
#define MAX_ITEMS               4
#define ITEM_INTERVAL_METERS    500
#define ITEM_SIZE               32.0f   /* 道具的邊長 */
#define ITEM_MAGNET_CHANCE      0.7f    /* 磁鐵的機率，其餘是護盾（磁鐵:護盾 約 2.3:1） */
#define MAGNET_SECONDS          5.0f    /* 磁鐵持續秒數 */
#define MAGNET_RANGE            400.0f  /* 金幣進入玩家前方這個距離內才飛過來，px */
#define MAGNET_PULL_SPEED       900.0f  /* 金幣飛向玩家的速度，px/s */
#define SHIELD_INVINCIBLE       1.0f    /* 護盾擋下碰撞後的無敵秒數 */
#define SHIELD_POP_SECONDS      0.32f   /* 撿到護盾後泡泡彈入的動畫時間 */

/* 角色：單局跑到這個距離後，可以在角色畫面按下解鎖。預設值，settings.txt 可以改 */
#define UNLOCK_METERS_B         800
#define UNLOCK_METERS_C         1500
#define UNLOCK_FADE_SECONDS     0.6f    /* 解鎖角色、買下配件時遮罩淡出的秒數 */

/* 存檔：%APPDATA%\Runner\save.txt。操作說明頁按兩次 RESET_KEY 重設進度 */
#define RESET_KEY               'R'     /* 只能用大寫字母，同 WALL_KEY */
#define RESET_NOTICE_SECONDS    1.5f    /* 重設後「Progress reset」顯示的秒數 */

/* 技能：B、C 跑步累積能量，集滿自動發動，期間同時有磁鐵效果 */
#define SKILL_ENERGY_METERS     600     /* 跑多遠能量集滿，技能期間不累積。預設值，settings.txt 可以改 */
#define SKILL_B_SECONDS         5.0f    /* B：畫面上的障礙變成金幣 */
#define SKILL_C_SECONDS         3.0f    /* C：無敵衝刺 */
#define DASH_SPEED_SCALE        2.0f    /* 衝刺時畫面捲動是平常的幾倍 */
#define DASH_HEIGHT             200.0f  /* 衝刺時腳離地面的高度，高過上層道路 */
#define DASH_RISE_SPEED         700.0f  /* 飛到衝刺高度的速度，px/s */
#define DASH_SAFE_SECONDS       1.2f    /* 衝刺結束落地後，這段時間內的障礙會先變成金幣 */
#define SHATTER_SECONDS         0.6f    /* B 把障礙變成金幣時，障礙炸成粒子散開的時間 */
#define DASH_SHIELD_REACH       160.0f  /* 衝刺防護罩：圓弧最前端在角色中心前方多遠，上下兩端接到畫面頂端與地面 */
#define KNOCK_SPEED_X           600.0f  /* 被 C 撞飛的障礙往右飛的速度（畫面座標），px/s */
#define KNOCK_SPEED_Y           700.0f  /* 往上飛的初速，px/s */
#define KNOCK_RANDOM            0.4f    /* 速度與旋轉隨機增加最多幾成，每個飛得不一樣 */
#define KNOCK_GRAVITY           1800.0f
#define KNOCK_SPIN              540.0f  /* 旋轉速度，度/s */

/* 造型商店：頭帶的價格，金幣。不存檔，模擬的生手連續玩約 6、7 分鐘買得齊 */
#define PRICE_BAND_RED          50
#define PRICE_BAND_YELLOW       100
#define PRICE_BAND_PURPLE       200
#define PRICE_BAND_BLACK        400

#endif
