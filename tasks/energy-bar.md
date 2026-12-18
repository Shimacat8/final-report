# 任務：能量條（給隊友的 agent）

分支：`feature/energy-bar`，從 main 開出。完成後通知專案負責人檢查，**不要自己合併進 main**。

## 目前的樣子

`render.c` 的 `draw_skill_bar`，由 `draw_hud` 呼叫，畫在畫面上方中間。

- **只在選用 B 或 C 時顯示**（`game_skill_seconds(who) > 0`）。角色 A 沒有技能，不顯示。
- **集氣中**：
  - `g->skill_energy` 從 0 到 1，每跑 `SKILL_ENERGY_METERS`（1000 公尺）集滿。
  - 集滿就自動發動，`skill_energy` 歸零。
  - 上方文字是技能名稱和百分比。
- **發動中**：
  - `game_skill_active(g)` 為 true，`g->skill_time` 從 `game_skill_seconds(who)` 倒數到 0。
  - 條顯示剩餘時間，文字是「技能名稱!」閃爍。
- **外觀**：目前是方塊版：灰色外框、灰底，填滿的顏色是角色顏色（`CHARACTERS[who].color`）。

## 要做的

把能量條改成森林風格，和選單畫面的面板一致。選單畫面用的是 `PANEL`、`PANEL_EDGE`、`PANEL_LINE`，以及 `roundness`、`grow`、`draw_panel`：

1. **外觀**：
   - 圓角的條，深綠色外框，淡色底。
   - 填滿的部分用角色顏色，上緣加一道亮色反光。
   - 每 25% 一條細刻度。
   - 左邊放一個小方塊，畫成角色的顏色和眼睛，表示是誰的技能。
2. **快集滿時**（例如超過 90%）：條外面一圈光在呼吸，填滿的前端有小火花。
3. **發動中**：
   - 條改成倒數，前端閃亮。
   - 文字「技能名稱!」維持醒目，但不要擋到上方的分數和金幣。
4. **文字**：技能名稱和百分比保留，位置可以微調，但不能和左上的金幣、右上的分數重疊。

## 範圍

- 只改 `draw_skill_bar` 這個函式。
- `roundness`、`grow` 定義在比較後面的選單區。需要用的話，在 `draw_skill_bar` 的正上方宣告它們的原型。不要把它們搬上來，搬動會和別的任務衝突。
- 不要改 `draw_hud` 和其他函式。
- 不需要改 `game.c`。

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
