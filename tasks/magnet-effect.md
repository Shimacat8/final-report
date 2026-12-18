# 任務：磁鐵特效（給隊友的 agent）

分支：`feature/magnet-effect`，從 main 開出。完成後通知專案負責人檢查，**不要自己合併進 main**。

## 目前的樣子

- **撿到磁鐵後**：`g->magnet_time` 從 `MAGNET_SECONDS`（5 秒）倒數到 0。
  - 玩家前方 `MAGNET_RANGE`（400 px）內的金幣會被吸起，`Coin.pulled` 變成 true，以 `MAGNET_PULL_SPEED` 飛向玩家。
  - 地面也會鋪滿金幣。
- **畫面上**：
  - 角色身上沒有任何磁鐵效果。
  - 被吸的金幣和一般金幣畫得一樣（`draw_field_coin`）。
  - 只有左上角狀態列（`draw_hud`）有磁鐵圖示和紅色倒數條。
- **圖示**：`draw_magnet`，紅色 U 形、兩端銀色。顏色是 `MAGNET`、`MAGNET_DARK`、`MAGNET_LIGHT`、`STEEL`。
- **B、C 的技能**也有磁鐵效果（`game.c` 的 `magnet_on`），但技能已經有自己的特效（`draw_skill_effect`）。這個任務**只處理道具磁鐵**，也就是 `g->magnet_time > 0` 的時候。

## 要做的

1. **磁鐵期間，角色周圍的磁場**：
   - 例如幾圈往角色收縮的弧線或波紋，或是紅色和銀色的小火花繞著角色。
   - 要看得出「正在吸東西」，又不能擋住前方的障礙。
2. **被吸起的金幣**（`c->pulled`）加上拖尾或閃光線，看得出它正飛向玩家。
3. **快結束時提醒**：
   - 剩不到 1 秒時，磁場閃爍或變淡。
   - 左上角的倒數條也一起閃。
   - 倒數條可以改成圓角，配合森林風格。

## 範圍

- 新的函式（例如 `draw_magnet_field`）放在 `draw_field_coin` 函式的正下方。
- `draw_field_coin`：可以改，加上被吸金幣的拖尾。
- `draw_world`：只在 `draw_skill_effect(g, p, body);` 那一行的下一行加一行呼叫。
- `draw_hud`：只改 `if (g->magnet_time > 0.0f) { ... }` 那一段，不要動下面護盾圖示那一行。
- 不需要改 `game.c`。如果真的需要新的欄位，照上面的規則加測試。

## 專案規則（三個任務共用）

先讀 `PLAN.md` 第 3、6 節和 `src/render.c` 開頭的色票。重點：

- **只改畫面**：`render.c` 只讀 `const GameState *`，不改遊戲狀態。`game.c`、`shop.c` 不能引用 raylib（測試不連結 render）。
- **座標**：邏輯座標 960×540，畫在 1920×1080 的畫布上（`Camera2D` 放大 2 倍），再縮放到視窗。
- **時間**：邏輯固定 60 Hz（`TICK`）。動畫用 `g->distance`（跑的距離，暫停時不動）或 `g->phase_time`（目前畫面經過的秒數）算，不要用 `GetTime()`，暫停時才會一起停。
- **需要新的計時欄位**：照 `Player` 的 `jump_time`、`land_time` 做法：
  - 在 `game.h` 加欄位，在 `game.c` 更新，暫停時不計時。
  - 在 `tests/test_game.c` 加測試。
- **半透明**：可以放心用 `Fade()`。畫布貼到視窗時不混色，不會變暗。
- **旋轉、縮放**：用 `rlPushMatrix`、`rlTranslatef`、`rlRotatef`、`rlScalef`，可參考 `draw_magnet`、`draw_player_block`。背面剔除已關閉，三角形頂點順序不影響。
- **風格**：森林主題、簡潔的平面風格。顏色先用 `render.c` 已有的色票，新顏色加在色票區並寫註解。
  - 特效不能蓋住障礙，讓玩家看不清楚會撞到什麼。
  - 特效也不能比障礙還搶眼。
- **檔案格式**：`src/` 的檔案是 CRLF 換行（`render.h` 除外），請保持原樣。不要整檔重新排版。

**避免和另外兩個任務衝突**：另外兩個分支同時在改 `render.c`。
- 新的函式放在下面指定的位置。
- 共用的函式（`draw_world`、`draw_hud`）只改指定的那幾行。
- 不要移動或重排其他程式碼。
- 不要改 `PLAN.md`，三個分支都改同一份清單會衝突，由專案負責人合併時統一更新。

**驗證**
- `mingw32-make`：不能有警告（`-Wall -Wextra`）。
- `mingw32-make test`：約 5 分鐘，最後一行要是 `N checks, 0 failed`。
- 實際試玩，也試一下縮小視窗和 F11 全螢幕。
- 想快點看到效果，可以暫時改 `src/config.h` 的數值（例如 `ITEM_INTERVAL_METERS` 改成 50，`SKILL_ENERGY_METERS` 改成 50），但**不要 commit `config.h` 的修改**。

**Git**
- 只在這個分支上工作，commit 並推送到這個分支。commit 訊息用英文。
- **不要合併進 main**，也不要刪除任何分支，由專案負責人檢查後合併。
- 完成前先 `git fetch`，再 `git merge origin/main`，把 main 最新的修改帶進來，重新編譯、跑測試。
- 完成時在最後一個 commit 刪除這個任務檔，並在 commit 訊息裡簡短說明做了哪些效果。
