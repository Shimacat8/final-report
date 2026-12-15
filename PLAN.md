# 2D 橫向跑酷遊戲：開發計畫

狀態：規劃中，尚未開始實作

## 1. 目標與範圍

玩家操控一個自動向前跑的角色，用跳躍和蹲下閃避障礙物。速度會越來越快，撞到就結束，比誰跑得遠。

**第一版要有**

- 跳躍、蹲下、空中快速下墜
- 兩類障礙物：地面障礙（單個或成群）、飛行障礙（不同高度）
- 速度遞增、計分、最高分存檔
- 標題、遊戲中、暫停、結束四個畫面，可立即重玩
- 音效（跳躍、里程碑、碰撞）與背景音樂，可靜音

**第一版不做**：二段跳、道具、多角色、關卡編輯、連線排行榜。等第一版完成後再挑（見第 9 節）。

## 2. 技術選型

| 項目 | 選擇 | 理由 |
|---|---|---|
| 語言 | C11 | 主體全部用 C |
| 函式庫 | raylib 5.x | 本身就是 C 函式庫，視窗、繪圖、音效、輸入都包含在內，zlib 授權 |
| 編譯器 | MSYS2 UCRT64 的 gcc | 這台電腦已安裝（14.2.0） |
| 建置 | Makefile + mingw32-make | 已安裝，專案規模不需要 CMake |

**為什麼不用 SDL2**：SDL2 也可行，但圖片、音效、文字要另外裝 SDL2_image、SDL2_mixer、SDL2_ttf，設定和程式碼都比較多。

**如果課程不准用外部函式庫**：改用 Windows 內建的 GDI（繪圖）和 winmm（音效）。因為遊戲邏輯不碰 raylib，只需要重寫 `render.c`、`audio.c` 和 `main.c`。

## 3. 架構

```
            GameInput                 const GameState*
 main.c ──────────────▶ game.c ──────────────────────▶ render.c
(主迴圈、輸入)          (遊戲邏輯)
                           │  events(跳躍、碰撞…)
                           └──────────────────────────▶ audio.c
```

三個模組的分工：

| 模組 | 負責 | 不可以做 |
|---|---|---|
| **game** 遊戲邏輯 | 物理、碰撞、障礙生成、計分、狀態切換 | 引用 raylib、讀鍵盤、畫圖、播音、讀寫檔案 |
| **audio** 音效 | 載入音檔，依事件播放，管理背景音樂與靜音 | 判斷遊戲規則、修改遊戲狀態 |
| **render** 渲染 | 載入圖片，依遊戲狀態畫出畫面 | 修改遊戲狀態（只拿到 `const` 指標） |

`main.c` 負責把三者接起來：讀輸入、跑主迴圈、呼叫各模組。最高分的讀寫放在 `storage.c`。

三條規則：

1. **`game.c` 不引用 `raylib.h`**。這樣邏輯可以脫離視窗單獨測試，也能更換底層函式庫。
2. **邏輯不直接呼叫音效**，只記錄「發生了什麼事件」，由 `main.c` 轉交給 audio。
3. **audio 和 render 互不相依**。

### 目錄結構

```
final-report/
├── PLAN.md
├── README.md            編譯方式、操作說明
├── Makefile
├── .gitignore           忽略 build/
├── src/
│   ├── main.c           主迴圈、輸入
│   ├── game.h / game.c  遊戲邏輯
│   ├── config.h         所有可調數值(重力、速度、間距…)
│   ├── audio.h / audio.c
│   ├── render.h / render.c
│   └── storage.h / storage.c
├── tests/
│   └── test_game.c      邏輯測試,不需要 raylib
└── assets/
    ├── images/
    ├── sounds/
    └── CREDITS.md       素材來源與授權
```

## 4. 模組介面（草案）

```c
/* game.h */
typedef enum { PHASE_TITLE, PHASE_PLAYING, PHASE_PAUSED, PHASE_GAME_OVER } GamePhase;

typedef struct {
    bool jump_pressed;   /* 這一刻剛按下 */
    bool jump_held;      /* 持續按著，用來控制跳躍高度 */
    bool duck_held;
    bool pause_pressed;
} GameInput;

enum {                   /* 事件用位元旗標，可同時發生多個 */
    EVENT_JUMP      = 1 << 0,
    EVENT_LAND      = 1 << 1,
    EVENT_MILESTONE = 1 << 2,
    EVENT_DEATH     = 1 << 3
};

typedef struct {
    GamePhase phase;
    Player    player;
    Obstacle  obstacles[MAX_OBSTACLES];  /* 固定大小陣列，不用 malloc */
    float     speed, distance, phase_time;
    int       score, high_score;
    uint32_t  rng;                       /* 自帶亂數狀態，測試可重現 */
    unsigned  events;
} GameState;

void     game_init(GameState *g, uint32_t seed, int high_score);
void     game_update(GameState *g, const GameInput *in, float dt);
unsigned game_take_events(GameState *g);      /* 取出事件並清空 */

/* audio.h */
void audio_init(void);                        /* 失敗時進入無聲模式 */
void audio_update(unsigned events, GamePhase phase);
void audio_toggle_mute(void);
void audio_shutdown(void);

/* render.h */
bool render_init(void);
void render_draw(const GameState *g);
void render_shutdown(void);

/* storage.h */
int  storage_load_high_score(void);           /* 檔案不存在或損壞時回傳 0 */
bool storage_save_high_score(int score);
```

介面定案後，三個模組可以分頭開發。

### 主迴圈

邏輯固定每秒更新 60 次，和畫面更新率分開，遊戲速度才不會因電腦快慢而改變。

```c
while (!WindowShouldClose()) {
    read_input(&input);                  /* pressed 類用累加，不覆蓋 */
    acc += fminf(GetFrameTime(), 0.25f); /* 避免卡頓後一次補太多步 */
    while (acc >= TICK) {
        game_update(&game, &input, TICK);
        clear_pressed(&input);           /* 一次按鍵只觸發一次 */
        acc -= TICK;
    }
    audio_update(game_take_events(&game), game.phase);
    render_draw(&game);
}
```

`pressed` 要保留到下一次邏輯更新才清除。否則在 144Hz 螢幕上，有些畫面沒有執行邏輯更新，按鍵就會遺失。

## 5. 遊戲規則與初始數值

虛擬畫面為 960×540，再等比例縮放到視窗大小。以下數值是起點，全部放在 `config.h`，試玩後再調整。

| 項目 | 數值 | 說明 |
|---|---|---|
| 地面 Y 座標 | 440 | |
| 玩家大小 | 站 44×48，蹲 56×28 | 碰撞框比圖片略小，避免「明明沒碰到」的感覺 |
| 重力 / 起跳速度 | 2800 / 900 px/s | 跳躍高度約 145 px，滯空約 0.64 秒 |
| 前進速度 | 360 起，每秒 +6，上限 900 px/s | 約 90 秒達到上限 |
| 分數 | 距離 ÷ 40 | 開局約每秒 9 分 |
| 里程碑 | 每 100 分 | 播音效，分數閃爍 |
| 小型地面障礙 | 24×48，1 到 3 個一組 | |
| 大型地面障礙 | 36×70，1 到 2 個一組 | 速度超過 500 後可出現 3 個一組 |
| 飛行障礙 | 46×32，300 分後出現 | 低：要跳；中：可蹲可跳；高：不用動 |

**操作**：空白鍵或 ↑ 跳躍（兼開始、重玩），↓ 蹲下（空中為快速下墜），P 暫停，M 靜音，ESC 離開。

**狀態切換**

```
標題 ──跳躍──▶ 遊戲中 ──碰撞──▶ 結束 ──跳躍(0.5 秒後才接受)──▶ 遊戲中
                │  ▲
                └P─┘ 暫停
```

結束後的 0.5 秒延遲，是為了避免玩家死亡瞬間還在按跳躍而直接重開。

**障礙一定要躲得過**

- 最小間距 = 目前速度 × 0.9 秒（滯空 0.64 秒加反應時間），實際間距在最小值的 1 到 1.6 倍之間隨機。
- 障礙寬度加玩家寬度，必須小於「目前速度 × 跳躍中高於障礙的時間」。以最慢的 360 px/s 計算，大型 2 個一組需要 116 px，可用 166 px，可以通過；3 個一組需要 152 px，太勉強，所以限制速度超過 500 才出現。

## 6. 音效與美術

**音效**

| 事件 | 聲音 |
|---|---|
| `EVENT_JUMP` | 短促上揚音 |
| `EVENT_MILESTONE` | 兩聲提示音 |
| `EVENT_DEATH` | 低沉撞擊音，背景音樂停止 |
| 遊戲中 | 背景音樂循環，暫停時一起暫停 |

短音效用 WAV（可用 sfxr 類工具產生），背景音樂用 OGG。

**美術**

- 先用純色方塊開發，玩法確定後再換圖。
- 圖片載入失敗時退回方塊，不讓程式當掉。
- 背景分成天空、遠景、地面三層，以不同速度捲動製造景深。
- 角色動畫：跑步 2 到 4 格、跳躍、蹲下、死亡。
- 角色自行設計，不直接使用 Chrome 小恐龍的圖。外部素材優先選 CC0，並記錄在 `CREDITS.md`。

## 7. 開發階段

每個階段結束時都要能編譯、能執行。

| 階段 | 內容 | 完成標準 |
|---|---|---|
| **M0 環境** | 安裝 raylib、Makefile、目錄骨架 | `mingw32-make run` 開出視窗；測試能執行 |
| **M1 邏輯** | `game.c` 全部規則與測試，畫面用方塊 | 能完整玩一局並重玩，測試全過 |
| **M2 音效** | `audio.c`、事件串接、靜音 | 各事件聲音正確；沒有音訊裝置時仍可玩 |
| **M3 渲染** | 圖片、動畫、捲動背景、分數與各畫面 UI | 方塊全部換成圖片；縮放視窗不變形 |
| **M4 手感** | 長按跳高、短按跳低、難度曲線、最高分存檔 | 找幾個人試玩並調過數值；重開程式後最高分還在 |
| **M5 交付** | README、打包、素材授權整理 | 在沒裝 MSYS2 的電腦上能執行 |

M1 最重要：方塊版如果不好玩，換上圖片也不會變好玩。

## 8. 測試與風險

**自動測試**（`tests/test_game.c`，不開視窗）

- 跳躍會落回地面，空中不能再跳
- 蹲下時碰撞框變小，能躲過中高度飛行障礙
- 碰撞判定：重疊、剛好相鄰、分開三種情況
- 生成 10,000 個障礙，間距都不小於最小值，寬度都符合第 5 節的限制
- 速度不超過上限；相同亂數種子會得到相同結果
- 暫停時狀態不變；重玩時分數歸零但保留最高分

**手動測試**：畫面、音效、按鍵手感、縮放視窗、長時間遊玩。

**已知風險**

| 風險 | 處理方式 |
|---|---|
| 本機 MSYS2 套件清單停在 2024 年 12 月，直接安裝可能找不到檔案 | 先執行 `pacman -Syu` 再安裝。gcc 也會一起更新 |
| 專案路徑含空格（`d:\final report\`），Makefile 容易出錯 | Makefile 一律使用相對路徑 |
| PowerShell 裡不一定有 `mkdir -p`、`rm` 等指令 | M0 時直接在 PowerShell 測試建置 |
| 從其他資料夾啟動時找不到素材 | 以執行檔所在位置尋找 `assets/` |
| raylib 預設字型沒有中文 | UI 先用英文與數字；要中文就另外載入字型 |
| 換電腦後缺少 DLL | M0 就確認能否靜態連結，不要等到交付才處理 |

**安裝指令**（M0 時在 MSYS2 UCRT64 終端機執行）

```bash
pacman -Syu        # 若要求關閉視窗，重開後再執行一次
pacman -S mingw-w64-ucrt-x86_64-raylib
```

## 9. 開工前要確認的事

| 問題 | 沒有特別指定時的做法 |
|---|---|
| 課程是否允許使用 raylib？ | 允許 |
| 只需要在 Windows 上執行嗎？ | 是 |
| 角色與世界觀的主題？ | M1 先用方塊，M3 前決定 |
| 是否有指定要展示的 C 語言技巧（例如動態記憶體、鏈結串列、檔案處理）？ | 沒有；目前設計已用到結構、指標、列舉、位元運算、檔案處理 |

**第一版完成後可以加的功能**（依建議順序）：日夜切換、二段跳、護盾或磁鐵等道具、前十名排行榜、多角色選擇。
