# 2D 橫向跑酷遊戲：開發計畫

狀態：M0 完成，準備開始 M1

## 1. 目標與範圍

玩家操控一個自動向前跑的角色，用跳躍和蹲下閃避障礙物。速度會越來越快，撞到就結束。跑得越遠分數越高，途中收集的金幣可以解鎖道具和角色。

純單機遊戲，不連網，沒有排行榜，只記錄自己的最高分。

**第一版要有**

- 跳躍、蹲下、空中快速下墜
- 兩類障礙物：地面障礙（單個或成群）、飛行障礙（不同高度）
- 速度遞增，以距離計分
- 金幣隨機出現在路上，跨局累積
- 商店：用金幣解鎖 2 種道具、2 個額外角色
- 存檔：最高分、金幣、已解鎖與已選用的項目
- 標題、商店、遊戲中、暫停、結束五個畫面，可立即重玩
- 音效（跳躍、金幣、購買、里程碑、碰撞）與背景音樂，可靜音

**第一版不做**：二段跳、角色專屬能力、關卡編輯。等第一版完成後再挑（見第 10 節）。

## 2. 技術選型

| 項目 | 選擇 | 理由 |
|---|---|---|
| 語言 | C11 | 主體全部用 C |
| 函式庫 | raylib 6.x | 本身就是 C 函式庫，視窗、繪圖、音效、輸入都包含在內，zlib 授權 |
| 編譯器 | MSYS2 UCRT64 的 gcc | 兩人使用相同環境，避免編譯結果不同 |
| 建置 | Makefile + mingw32-make | 專案規模不需要 CMake |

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
| **game** 遊戲邏輯 | 物理、碰撞、障礙與金幣生成、計分、道具效果、商店、狀態切換 | 引用 raylib、讀鍵盤、畫圖、播音、讀寫檔案 |
| **audio** 音效 | 載入音檔，依事件播放，管理背景音樂與靜音 | 判斷遊戲規則、修改遊戲狀態 |
| **render** 渲染 | 載入圖片，依遊戲狀態畫出畫面 | 修改遊戲狀態（只拿到 `const` 指標） |

`main.c` 負責把三者接起來：讀輸入、跑主迴圈、呼叫各模組。存檔的讀寫放在 `storage.c`。商店規則（價格、購買、選用）屬於遊戲邏輯，但獨立成 `shop.c`，避免 `game.c` 太大。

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
├── .gitignore           忽略編譯產物與存檔
├── src/
│   ├── main.c           主迴圈、輸入
│   ├── game.h / game.c  遊戲邏輯
│   ├── config.h         所有可調數值(重力、速度、間距…)
│   ├── shop.h / shop.c  商店：購買、選用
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

編譯後 `game.exe` 和 `glfw3.dll` 會放在專案根目錄，與 `assets/` 同一層，和交付給玩家的結構相同。

## 4. 模組介面（草案）

```c
/* game.h */
typedef enum { PHASE_TITLE, PHASE_SHOP, PHASE_PLAYING, PHASE_PAUSED, PHASE_GAME_OVER } GamePhase;

typedef struct {
    bool jump_pressed;   /* 這一刻剛按下 */
    bool jump_held;      /* 持續按著，用來控制跳躍高度 */
    bool duck_held;
    bool pause_pressed;
    bool shop_pressed;   /* 進出商店 */
    bool menu_up_pressed, menu_down_pressed, confirm_pressed;
} GameInput;

enum {                   /* 事件用位元旗標，可同時發生多個 */
    EVENT_JUMP      = 1 << 0,
    EVENT_LAND      = 1 << 1,
    EVENT_MILESTONE = 1 << 2,
    EVENT_DEATH     = 1 << 3,
    EVENT_COIN      = 1 << 4,
    EVENT_SHIELD    = 1 << 5,   /* 護盾擋下一次碰撞 */
    EVENT_PURCHASE  = 1 << 6,
    EVENT_DENIED    = 1 << 7,   /* 金幣不足 */
    EVENT_SAVE      = 1 << 8    /* 存檔內容有變，請 main.c 寫檔 */
};

typedef enum { ITEM_NONE, ITEM_MAGNET, ITEM_SHIELD } ItemId;

typedef struct {         /* 跨局保留的資料，也是存檔內容 */
    int      high_score;
    int      coins;
    unsigned items_unlocked;       /* 位元旗標，每種道具一個位元 */
    unsigned characters_unlocked;
    int      item_selected;        /* ItemId */
    int      character_selected;
} SaveData;

typedef struct {
    GamePhase phase;
    Player    player;
    Obstacle  obstacles[MAX_OBSTACLES];  /* 固定大小陣列，不用 malloc */
    Coin      coins[MAX_COINS];
    SaveData  save;
    float     speed, distance, phase_time;
    int       score, run_coins;          /* 本局距離、本局金幣 */
    bool      shield_ready;
    float     invincible_time;
    int       shop_cursor;
    uint32_t  rng;                       /* 自帶亂數狀態，測試可重現 */
    unsigned  events;
} GameState;

void     game_init(GameState *g, uint32_t seed, const SaveData *save);
void     game_update(GameState *g, const GameInput *in, float dt);
unsigned game_take_events(GameState *g);      /* 取出事件並清空 */

/* shop.h，由 game_update 在商店畫面時呼叫 */
void shop_update(GameState *g, const GameInput *in);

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
void storage_load(SaveData *out);             /* 檔案不存在或損壞時給預設值 */
bool storage_save(const SaveData *save);
```

介面定案後，各模組可以同時開發。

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
    unsigned events = game_take_events(&game);
    if (events & EVENT_SAVE) storage_save(&game.save);
    audio_update(events, game.phase);
    render_draw(&game);
}
storage_save(&game.save);                /* 中途離開也保留金幣 */
```

`pressed` 要保留到下一次邏輯更新才清除。否則在 144Hz 螢幕上，有些畫面沒有執行邏輯更新，按鍵就會遺失。

## 5. 遊戲規則與初始數值

**解析度**

| 項目 | 尺寸 | 說明 |
|---|---|---|
| 邏輯座標 | 960×540 | `game.c` 只用這組座標 |
| 繪製畫面 | 1920×1080 | `render.c` 把邏輯座標放大 2 倍繪製 |
| 視窗預設 | 1280×720 | 可調整大小，F11 切換全螢幕；畫面等比例縮放，比例不符時留黑邊 |

以下的 px 都是邏輯座標。數值是起點，全部放在 `config.h`，試玩後再調整。

| 項目 | 數值 | 說明 |
|---|---|---|
| 地面 Y 座標 | 440 | |
| 玩家大小 | 站 44×48，蹲 56×28 | 碰撞框比圖片略小，避免「明明沒碰到」的感覺 |
| 重力 / 起跳速度 | 2800 / 900 px/s | 跳躍高度約 145 px，滯空約 0.64 秒 |
| 前進速度 | 360 起，每秒 +6，上限 900 px/s | 約 90 秒達到上限 |
| 分數 | 距離，40 px = 1 公尺 | 開局約每秒 9 公尺。金幣不計入分數 |
| 里程碑 | 每 100 公尺 | 播音效，分數閃爍 |
| 小型地面障礙 | 24×48，1 到 3 個一組 | |
| 大型地面障礙 | 36×70，1 到 2 個一組 | 速度超過 500 後可出現 3 個一組 |
| 飛行障礙 | 46×32，300 公尺後出現 | 低：要跳；中：可蹲可跳；高：不用動 |

**操作**：空白鍵或 ↑ 跳躍（兼開始、重玩），↓ 蹲下（空中為快速下墜），P 暫停，M 靜音，F11 全螢幕，ESC 離開。標題或結束畫面按 S 進商店；商店內 ↑↓ 選擇，Enter 購買或選用，S 返回。

**狀態切換**

```
標題 ──跳躍──▶ 遊戲中 ──碰撞──▶ 結束 ──跳躍(0.5 秒後才接受)──▶ 遊戲中
                │  ▲
                └P─┘ 暫停

標題、結束 ◀──S──▶ 商店
```

結束後的 0.5 秒延遲，是為了避免玩家死亡瞬間還在按跳躍而直接重開。

**障礙一定要躲得過**

- 最小間距 = 目前速度 × 0.9 秒（滯空 0.64 秒加反應時間），實際間距在最小值的 1 到 1.6 倍之間隨機。
- 障礙寬度加玩家寬度，必須小於「目前速度 × 跳躍中高於障礙的時間」。以最慢的 360 px/s 計算，大型 2 個一組需要 116 px，可用 166 px，可以通過；3 個一組需要 152 px，太勉強，所以限制速度超過 500 才出現。

### 金幣、道具與角色

**金幣**

- 每段障礙間距有 40% 機率出現一組，每組 3 到 5 枚。
- 兩種排法：在地面排成一列，或沿著跳躍弧線排在地面障礙上方。
- 金幣不會和障礙重疊，也不會引誘玩家跳向必死的位置。
- 撿到立刻加進總金幣，死亡或中途離開都不會損失。

**商店**

| 項目 | 價格 | 效果 |
|---|---|---|
| 磁鐵 | 150 | 自動吸取附近 150 px 內的金幣 |
| 護盾 | 300 | 每局擋下一次碰撞，之後無敵 1 秒 |
| 角色 B | 200 | 只換外觀 |
| 角色 C | 500 | 只換外觀 |

- 解鎖是永久的，不是消耗品。每局只能帶一種道具。
- 角色第一版只換外觀，碰撞框和跳躍都相同，難度只需要調一次。
- 估算每分鐘最多出現約 80 枚。若實際撿到 50 枚，全部解鎖共 1150 枚，約需玩 23 分鐘。展示時若嫌太久，降低價格即可。

## 6. 音效與美術

**音效**

| 事件 | 聲音 |
|---|---|
| `EVENT_JUMP` | 短促上揚音 |
| `EVENT_COIN` | 清脆短音，連續撿取時不能太吵 |
| `EVENT_PURCHASE` / `EVENT_DENIED` | 成功音 / 低沉錯誤音 |
| `EVENT_SHIELD` | 破裂音 |
| `EVENT_MILESTONE` | 兩聲提示音 |
| `EVENT_DEATH` | 低沉撞擊音，背景音樂停止 |
| 遊戲中 | 背景音樂循環，暫停時一起暫停 |

短音效用 WAV（可用 sfxr 類工具產生），背景音樂用 OGG。

**美術**

- 圖片以 1920×1080 畫面為準，尺寸是邏輯大小的 2 倍，例如站立的角色是 88×96，背景是 1920×1080。若做像素風，可以畫原尺寸再放大 2 倍。
- 先用純色方塊開發，玩法確定後再換圖。
- 圖片載入失敗時退回方塊，不讓程式當掉。
- 背景分成天空、遠景、地面三層，以不同速度捲動製造景深。
- 角色動畫：跑步 2 到 4 格、跳躍、蹲下、死亡。共 3 個角色，圖片尺寸與格數要一致。
- 另需金幣、道具圖示和護盾效果。
- 角色自行設計，不直接使用 Chrome 小恐龍的圖。外部素材優先選 CC0，並記錄在 `CREDITS.md`。

## 7. 開發階段

每個階段結束時都要能編譯、能執行。

| 階段 | 內容 | 完成標準 |
|---|---|---|
| **M0 環境** | 安裝 raylib、Makefile、目錄骨架 | `mingw32-make run` 開出視窗；測試能執行 |
| **M1 邏輯** | `game.c` 的跑酷規則、金幣與測試，畫面用方塊 | 能完整玩一局並重玩，測試全過 |
| **M2 商店與存檔** | `shop.c`、`storage.c`、兩種道具、角色選擇 | 能賺金幣、購買、選用；重開程式後資料還在 |
| **M3 音效** | `audio.c`、事件串接、靜音 | 各事件聲音正確；沒有音訊裝置時仍可玩 |
| **M4 渲染** | 圖片、動畫、捲動背景、分數與各畫面 UI | 方塊全部換成圖片；縮放視窗不變形 |
| **M5 手感** | 長按跳高、短按跳低、難度曲線、金幣與價格平衡 | 找幾個人試玩並調過數值 |
| **M6 交付** | README、打包、素材授權整理 | 在沒裝 MSYS2 的電腦上能執行 |

M2、M3、M4 互不依賴，M1 的介面定案後可以同時進行。

M1 最重要：方塊版如果不好玩，換上圖片也不會變好玩。

## 8. 測試與風險

**自動測試**（`tests/test_game.c`，不開視窗）

- 跳躍會落回地面，空中不能再跳
- 蹲下時碰撞框變小，能躲過中高度飛行障礙
- 碰撞判定：重疊、剛好相鄰、分開三種情況
- 生成 10,000 個障礙，間距都不小於最小值，寬度都符合第 5 節的限制
- 速度不超過上限；相同亂數種子會得到相同結果
- 暫停時狀態不變；重玩時分數歸零，但保留最高分與總金幣
- 金幣不和障礙重疊；每枚只能撿一次
- 金幣不足時不能購買且不扣款；已解鎖的項目不會重複扣款；未解鎖的不能選用
- 護盾每局只擋一次
- 存檔寫入再讀回內容相同；檔案不存在或損壞時使用預設值

**手動測試**：畫面、音效、按鍵手感、縮放視窗、長時間遊玩。

**已知風險**

| 風險 | 處理方式 |
|---|---|
| MSYS2 套件清單太舊，安裝時找不到檔案，或兩人版本不同 | 兩人都先執行 `pacman -Syu` 再安裝。gcc 也會一起更新 |
| 每個人的專案路徑不同，也可能含空格或中文 | Makefile 與程式一律使用相對路徑，不寫死絕對路徑 |
| PowerShell 裡不一定有 `mkdir -p`、`rm` 等指令 | M0 時直接在 PowerShell 測試建置 |
| 從其他資料夾啟動時找不到素材 | 以執行檔所在位置尋找 `assets/` |
| raylib 預設字型沒有中文 | UI 先用英文與數字；要中文就另外載入字型 |
| 換電腦後缺少 DLL | raylib 與 gcc 的函式庫已靜態連結；MSYS2 的 raylib 必須搭配 `glfw3.dll`，Makefile 會自動複製，打包時要一起附上 |

**環境安裝**（兩人都要做）

1. 安裝 [MSYS2](https://www.msys2.org/)，已安裝的可跳過。
2. 開啟「MSYS2 UCRT64」終端機，執行：

```bash
pacman -Syu        # 若要求關閉視窗，重開後再執行一次
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-raylib
```

3. 把 MSYS2 安裝位置下的 `ucrt64\bin` 加入 Windows 的 PATH，預設是 `C:\msys64\ucrt64\bin`。
4. 重開終端機，確認 `gcc --version` 和 `mingw32-make --version` 都有輸出。

只玩遊戲的人不需要安裝這些。

## 9. 待辦事項

兩人開發，做完一項勾一項。各階段的完成標準見第 7 節。

**M0 環境**（先完成這一段，再同時進行其他項目）

- [ ] 兩台電腦都裝好 raylib，確認能編譯（已完成 1 台）
- [x] Makefile：`run`、`test`、`clean`，自動抓取 `src/*.c`
- [x] `.gitignore`、目錄結構
- [x] 所有 `.h` 檔與空的函式，能編譯並開出視窗
- [x] 確認不需安裝 MSYS2 也能執行（需附 `glfw3.dll`）

**M1 邏輯**

- [ ] 主迴圈與輸入
- [ ] 跳躍、蹲下、快速下墜
- [ ] 地面障礙與飛行障礙生成，間距與寬度限制
- [ ] 碰撞判定
- [ ] 速度遞增、距離計分、里程碑
- [ ] 金幣生成與撿取
- [ ] 標題、遊戲中、暫停、結束的切換與重玩
- [ ] 方塊版畫面
- [ ] 邏輯測試

**M2 商店與存檔**

- [ ] 存檔讀寫，檔案損壞時使用預設值
- [ ] 商店的購買與選用
- [ ] 磁鐵、護盾
- [ ] 角色選擇
- [ ] 商店與存檔測試

**M3 音效**

- [ ] 準備音效與背景音樂，記錄授權
- [ ] 依事件播放音效
- [ ] 背景音樂循環、暫停、靜音
- [ ] 沒有音訊裝置時仍可執行

**M4 渲染**

- [ ] 決定主題，準備 3 個角色、障礙、金幣、道具、背景的圖片，記錄授權
- [ ] 角色動畫
- [ ] 三層捲動背景
- [ ] 分數、金幣與各畫面 UI，含商店
- [ ] 1920×1080 繪製、視窗縮放、F11 全螢幕

**M5 手感與 M6 交付**

- [ ] 長按跳高、短按跳低
- [ ] 找人試玩，調整難度、金幣數量與價格
- [ ] README：編譯方式與操作說明
- [ ] 打包，在沒裝 MSYS2 的電腦上測試

### Git 用法

- M0 直接在 `main` 完成並推上去，之後每做一個功能就從 `main` 開一個分支，例如 `feature/coins`。
- 功能完成後發 PR，由另一人看過再合併，然後刪掉分支。`main` 隨時都要能編譯、能執行。
- 開工前先把最新的 `main` 合併進自己的分支。
- 動手前先說一聲要做哪一項，避免重複。要改 `game.h`、`config.h`、`main.c` 這些共用檔案時也一樣。
- 圖片和音檔無法合併，同一個檔案不要兩人同時改。

## 10. 開工前要確認的事

| 問題 | 沒有特別指定時的做法 |
|---|---|
| 課程是否允許使用 raylib？ | 允許 |
| 只需要在 Windows 上執行嗎？ | 是 |
| 角色與世界觀的主題？ | M1 先用方塊，M4 前決定 |
| 是否有指定要展示的 C 語言技巧（例如動態記憶體、鏈結串列、檔案處理）？ | 沒有；目前設計已用到結構、指標、列舉、位元運算、檔案處理 |

**第一版完成後可以加的功能**（依建議順序）：日夜切換、二段跳、角色專屬能力、更多道具與角色。
