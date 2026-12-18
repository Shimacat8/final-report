# 任務：護盾特效（給隊友的 agent）

分支：`feature/shield-effect`，從 main 開出。完成後通知專案負責人檢查，**不要自己合併進 main**。

## 目前的樣子

- **撿到護盾後**：`render.c` 的 `draw_world` 最後的 `if (g->shield_ready) { ... }` 會在角色外面畫一個泡泡。泡泡有淡色填滿、深色外框、左上的反光，邊緣微微閃動。
- **護盾擋下碰撞時**（`game.c` 第 935 行附近）：
  - `shield_ready` 變成 false。
  - `invincible_time` 設成 `SHIELD_INVINCIBLE`（1 秒），之後每個 tick 遞減到 0。目前只有護盾會設定它。
  - 畫面上泡泡直接消失，角色閃爍（`draw_world` 裡 `invincible_time > 0` 那一行）。
- **圖示**：道具和左上角狀態列的盾牌是 `draw_shield_badge`，顏色是 `SHIELD`、`SHIELD_DARK`、`SHIELD_LIGHT`。

## 要做的

1. **擋下碰撞時，泡泡破掉**：
   - 碎片往外飛、淡出。
   - 一圈白色的光環往外擴散。
   - 用 `SHIELD_INVINCIBLE - g->invincible_time` 當作經過的秒數，不需要新的欄位。
   - 只在 `!g->shield_ready && g->invincible_time > 0` 時畫。
2. **撿到護盾的瞬間，泡泡從小彈到原本大小**（稍微超過再縮回）。
   - 目前沒有「撿到後經過多久」的資料。
   - 需要的話照上面的規則在 `GameState` 加一個計時欄位，例如 `shield_time`，並加測試。
3. **泡泡本身**可以再精緻一點，例如：
   - 沿著邊緣慢慢轉的高光。
   - 很淡的六角格紋。
   - 維持現在的配色和簡潔感，不要擋住角色和前方的障礙。

## 範圍

- 新的函式（例如 `draw_shield_bubble`、`draw_shield_break`）放在 `draw_item_icon` 函式的正下方。
- `draw_world` 只改最後的 `if (g->shield_ready) { ... }` 那一段，改成呼叫你的函式。
- 不要改 `draw_hud`，磁鐵任務會改到那裡。
- 如果要加計時欄位，才需要改 `game.h`、`game.c`、`tests/test_game.c`。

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
