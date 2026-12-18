/* 方塊版畫面。M4 會換成圖片，並改為 1920×1080 繪製。 */
#include "render.h"

#include <math.h>
#include <stdio.h>

#include "raylib.h"
#include "rlgl.h"

#include "shop.h"

static const Color SKY       = { 240, 244, 248, 255 };
static const Color INK       = {  45,  55,  72, 255 };
static const Color MUTED     = { 113, 128, 150, 255 };
static const Color ACCENT    = { 221, 107,  32, 255 };
static const Color GROUND    = { 203, 213, 224, 255 };
static const Color PLAYER    = {  49, 130, 206, 255 };
static const Color PLANT     = {  47, 133,  90, 255 };
static const Color COIN      = { 236, 181,  32, 255 };
static const Color COIN_EDGE = { 183, 121,  31, 255 };
static const Color COIN_DEEP  = { 214, 150,  28, 255 };   /* 金幣的內圈與刻痕 */
static const Color COIN_LIGHT = { 255, 236, 150, 255 };   /* 金幣的反光 */
static const Color SHIELD    = {  49, 151, 149, 255 };
static const Color SHIELD_DARK  = {  20,  78,  82, 255 };   /* 護盾的輪廓 */
static const Color SHIELD_LIGHT = { 150, 220, 210, 255 };
static const Color MAGNET       = { 214,  52,  52, 255 };
static const Color MAGNET_DARK  = { 104,  22,  30, 255 };   /* 磁鐵的輪廓 */
static const Color MAGNET_LIGHT = { 248, 128, 116, 255 };
static const Color STEEL        = { 226, 232, 238, 255 };   /* 磁鐵兩端 */
static const Color STEEL_DARK   = { 150, 160, 172, 255 };
static const Color ITEM_GLOW    = { 255, 250, 214, 255 };   /* 地圖上道具後面的光 */

/* 森林：天空、遠山、樹林、草叢、地面。越遠越淡、越偏藍。
 * 背景整體比遊戲中的障礙、角色淡，前景才看得清楚 */
static const Color SKY_TOP      = { 150, 205, 235, 255 };
static const Color SKY_BOTTOM   = { 224, 243, 236, 255 };
static const Color MOUNTAIN     = { 178, 210, 216, 255 };
static const Color HILL         = { 140, 186, 170, 255 };
static const Color TREE_BACK    = { 142, 192, 166, 255 };
static const Color TREE_FRONT   = { 118, 176, 142, 255 };
static const Color TRUNK        = { 120, 104,  92, 255 };
static const Color BUSH         = { 100, 160, 112, 255 };
static const Color BUSH_LIGHT   = { 126, 182, 128, 255 };
static const Color CLOUD        = { 250, 252, 255, 255 };
static const Color GRASS        = { 120, 186,  78, 255 };
static const Color GRASS_DARK   = {  82, 148,  60, 255 };
static const Color DIRT         = { 150, 108,  70, 255 };
static const Color DIRT_DARK    = { 112,  78,  50, 255 };
static const Color PEBBLE       = { 182, 144, 104, 255 };

/* 森林障礙：比背景深、飽和，一眼就看得出來 */
static const Color WOOD         = { 139,  94,  60, 255 };
static const Color WOOD_DARK    = {  98,  64,  42, 255 };
static const Color WOOD_LIGHT   = { 204, 160, 110, 255 };
static const Color STONE        = { 128, 132, 140, 255 };
static const Color STONE_MID    = { 112, 116, 126, 255 };
static const Color STONE_DARK   = {  78,  82,  92, 255 };
static const Color STONE_LIGHT  = { 168, 172, 178, 255 };
static const Color MOSS         = {  96, 150,  62, 255 };
static const Color BEE          = { 244, 192,  40, 255 };
static const Color BEE_STRIPE   = {  42,  36,  32, 255 };
static const Color WING         = { 226, 240, 250, 255 };
static const Color WING_EDGE    = { 160, 188, 208, 255 };
static const Color CROW         = {  46,  46,  60, 255 };
static const Color CROW_LIGHT   = {  78,  80, 100, 255 };
static const Color BEAK         = { 236, 150,  40, 255 };
static const Color VINE         = {  60, 112,  56, 255 };
static const Color VINE_DARK    = {  44,  86,  46, 255 };
static const Color LEAF         = {  96, 160,  72, 255 };
static const Color LEAF_DARK    = {  72, 130,  60, 255 };
static const Color BRANCH       = { 182, 124,  74, 255 };
static const Color BRANCH_EDGE  = {  58,  36,  24, 255 };
static const Color THORN        = { 190,  44,  44, 255 };   /* 刺是鮮紅色，紅色就是危險 */
static const Color THORN_LIGHT  = { 230,  90,  74, 255 };
static const Color THORN_DARK   = {  84,  22,  28, 255 };   /* 輪廓，讓刺在草地和樹林前面都看得清楚 */
static const Color THORN_TIP    = { 255, 216, 176, 255 };

/* 角色畫面的說明文字。名稱與技能在 M2.5 定案前都是暫定。 */
typedef struct {
    const char *name;
    Color       color;          /* 方塊版的代表色，M4 換成角色圖片 */
    const char *skill;
    const char *skill_name;     /* 能量條上的名稱 */
    const char *lines[3];
} CharacterInfo;

static const CharacterInfo CHARACTERS[CHARACTER_COUNT] = {
    [CHARACTER_A] = { "Character A", {  49, 130, 206, 255 },
                      "No skill", "", { "The classic runner.", "", "" } },
    [CHARACTER_B] = { "Character B", {  56, 161, 105, 255 },
                      "Skill: Coin Touch", "COIN TOUCH", { "Turns obstacles into coins", "for a while.",
                                             "Also pulls in coins like a magnet." } },
    [CHARACTER_C] = { "Character C", { 214,  63, 140, 255 },
                      "Skill: Dash", "DASH", { "Invincible: flies forward fast through",
                                       "every obstacle. No control while dashing.",
                                       "Also pulls in coins like a magnet." } },
};

/* 造型商店的配件。方塊版是純色頭帶，M4 換成圖片 */
typedef struct {
    const char *name;
    Color       color;
} AccessoryInfo;

static const AccessoryInfo ACCESSORIES[ACCESSORY_COUNT] = {
    [ACCESSORY_RED]    = { "Red Band",    { 229,  62,  62, 255 } },
    [ACCESSORY_YELLOW] = { "Yellow Band", { 236, 201,  75, 255 } },
    [ACCESSORY_PURPLE] = { "Purple Band", { 128,  90, 213, 255 } },
    [ACCESSORY_BLACK]  = { "Black Band",  {  26,  32,  44, 255 } },
};


/* 畫布：整個畫面先畫在這裡（1920×1080），再縮放到視窗 */
static RenderTexture2D canvas;

bool render_init(void)
{
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Runner");
    if (!IsWindowReady()) return false;
    SetWindowMinSize(WINDOW_MIN_WIDTH, WINDOW_MIN_HEIGHT);
    SetTargetFPS(60);

    /* 背景的山稜線用三角形拼成，頂點順序不固定，不剔除背面 */
    rlDisableBackfaceCulling();

    canvas = LoadRenderTexture(RENDER_WIDTH, RENDER_HEIGHT);
    if (!IsRenderTextureValid(canvas)) return false;
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_BILINEAR);  /* 縮小時比較平滑 */
    return true;
}

void render_toggle_fullscreen(void)
{
    /* 真正的全螢幕會改變螢幕解析度、切換時黑屏，無邊框視窗比較順 */
    ToggleBorderlessWindowed();
}

/* 畫布放進視窗的位置：等比例放到最大，置中，其餘留黑邊 */
static Rectangle canvas_in_window(void)
{
    float w = (float)GetScreenWidth(), h = (float)GetScreenHeight();
    float scale = fminf(w / RENDER_WIDTH, h / RENDER_HEIGHT);
    float cw = RENDER_WIDTH * scale, ch = RENDER_HEIGHT * scale;
    return (Rectangle){ floorf((w - cw) / 2.0f), floorf((h - ch) / 2.0f), cw, ch };
}

static void text_center(const char *text, int y, int size, Color color)
{
    DrawText(text, (LOGIC_WIDTH - MeasureText(text, size)) / 2, y, size, color);
}

static void text_right(const char *text, int right, int y, int size, Color color)
{
    DrawText(text, right - MeasureText(text, size), y, size, color);
}

/* 在方框正中間 */
static void text_center_in(const char *text, Rectangle box, int size, Color color)
{
    DrawText(text, (int)(box.x + (box.width - (float)MeasureText(text, size)) / 2.0f),
             (int)(box.y + (box.height - (float)size) / 2.0f), size, color);
}

/* 金幣：深色外框、內圈、中間一道刻痕，左上的邊緣有反光。
 * turn 是轉動的角度（弧度），0 是正面：轉動時正面變窄、變暗，旁邊露出硬幣的厚度。
 * glint 是右上角閃光的強度，0 到 1。 */
static void draw_coin(float x, float y, float turn, float glint)
{
    float r = COIN_RADIUS;
    float sx = fmaxf(fabsf(cosf(turn)), 0.1f);      /* 正面的寬度比例 */
    float side = 3.0f * sinf(turn);                  /* 露出的厚度，正負代表在哪一邊 */
    Vector2 face = { x + side / 2.0f, y };
    Vector2 back = { x - side / 2.0f, y };
    Color thick = ColorBrightness(COIN_EDGE, -0.3f);
    Color body = ColorBrightness(COIN, -0.25f * (1.0f - sx));   /* 轉到側面時比較暗 */

    /* 厚度：背面的橢圓加上兩面之間的長方形 */
    DrawEllipseV(back, r * sx, r, thick);
    DrawRectangleRec((Rectangle){ fminf(back.x, face.x), y - r, fabsf(side), 2.0f * r }, thick);

    DrawEllipseV(face, r * sx, r, COIN_EDGE);
    DrawEllipseV(face, (r - 1.6f) * sx, r - 1.6f, body);
    DrawEllipseV(face, (r - 3.6f) * sx, r - 3.6f, COIN_DEEP);   /* 內圈 */
    DrawEllipseV(face, (r - 4.8f) * sx, r - 4.8f, body);

    /* 刻痕：深色的直條，左邊一條亮線像是壓出來的 */
    float slit_w = 2.4f * sx, slit_h = 8.0f;
    DrawRectangleRounded((Rectangle){ face.x - slit_w / 2.0f, y - slit_h / 2.0f, slit_w, slit_h },
                         1.0f, 4, COIN_EDGE);
    DrawRectangleRec((Rectangle){ face.x - slit_w / 2.0f - 0.8f * sx, y - slit_h / 2.0f + 1.0f,
                                  0.8f * sx, slit_h - 2.0f }, COIN_LIGHT);

    /* 左上邊緣的反光：沿著外圈排一串小圓點，轉到側面時淡掉 */
    float shine_alpha = fmaxf(0.0f, sx - 0.5f) * 2.0f;
    for (int k = 0; k <= 6 && shine_alpha > 0.0f; k++) {
        float a = (200.0f + 10.0f * (float)k) * DEG2RAD;
        Vector2 dot = { face.x + cosf(a) * (r - 2.6f) * sx, y + sinf(a) * (r - 2.6f) };
        DrawCircleV(dot, 0.9f, Fade(COIN_LIGHT, shine_alpha));
    }

    if (glint > 0.0f) {
        Vector2 c = { face.x + 0.55f * r, y - 0.6f * r };
        float len = 5.0f * glint;
        Color shine = Fade(WHITE, glint);
        DrawLineEx((Vector2){ c.x, c.y - len }, (Vector2){ c.x, c.y + len }, 1.0f, shine);
        DrawLineEx((Vector2){ c.x - len, c.y }, (Vector2){ c.x + len, c.y }, 1.0f, shine);
        DrawCircleV(c, 1.4f * glint, shine);
    }
}

/* 路上的金幣：一直在轉，相鄰的金幣角度錯開，一排看起來像波浪；轉到正面時閃一下 */
static void draw_field_coin(const GameState *g, const Coin *c)
{
    float world_x = c->x + g->distance;
    float turn = g->distance / 90.0f + world_x * 0.02f;
    float front = cosf(turn);
    float glint = front > 0.92f ? (front - 0.92f) / 0.08f : 0.0f;
    draw_coin(c->x, c->y, turn, glint);
}

static void draw_wallet(const GameState *g)
{
    draw_coin(34, 34, 0.0f, 0.0f);
    DrawText(TextFormat("%d", g->progress.coins), 52, 24, 20, INK);
}

/* 頭帶：綁在角色頭頂、眼睛上方，後面（左邊）有兩條飄動的帶子。
   (x, y) 是角色外觀的左上角，w 是寬度，scale 是放大倍數（遊戲中 1，預覽 2），time 讓帶子飄動 */
static void draw_headband(float x, float y, float w, float scale, Color color, float time)
{
    float s = scale;
    Color dark = ColorBrightness(color, -0.35f);
    float band_y = y + 1.0f * s, band_h = 6.0f * s;
    float knot_y = band_y + band_h / 2.0f;
    Vector2 knot = { x - 1.0f * s, knot_y };
    float wave = sinf(time * 12.0f) * 2.0f * s;
    DrawLineEx(knot, (Vector2){ x - 17.0f * s, knot_y - 4.0f * s + wave }, 4.0f * s, color);
    DrawLineEx(knot, (Vector2){ x - 14.0f * s, knot_y + 7.0f * s - wave }, 4.0f * s, dark);
    DrawRectangleRec((Rectangle){ x - 1.0f * s, band_y, w + 2.0f * s, band_h }, color);
    DrawRectangleRec((Rectangle){ x - 1.0f * s, band_y + band_h - 1.0f * s, w + 2.0f * s, 1.0f * s }, dark);
    DrawRectangleRec((Rectangle){ x - 4.0f * s, knot_y - 3.0f * s, 5.0f * s, 6.0f * s }, dark);
}

/* 牆壁前面閃爍的按鍵提示 */
static void draw_wall_key(const GameState *g, const Obstacle *o)
{
    const float size = 40.0f;
    Rectangle key = { o->x + (o->w - size) / 2.0f, GROUND_Y - PLAYER_STAND_H - 60.0f, size, size };
    bool  lit = (int)(g->phase_time * 10.0f) % 2 == 0;
    Color fill = lit ? ACCENT : RAYWHITE;
    Color ink = lit ? RAYWHITE : INK;

    DrawRectangleRec(key, fill);
    DrawRectangleLinesEx(key, 3.0f, ink);
    char name[2] = { WALL_KEY, '\0' };
    DrawText(name, (int)(key.x + (size - (float)MeasureText(name, 30)) / 2.0f), (int)key.y + 6, 30, ink);
}

/* 紅色 U 形磁鐵，兩端是銀色，開口朝右上。座標以圖示中心為原點，大小約 32。 */
static void draw_magnet(void)
{
    const float r = 13.0f, w = 7.5f, cy = 1.0f, leg = -8.0f, tip = -14.0f, o = 2.0f;
    Vector2 c = { 0.0f, cy };

    rlRotatef(35.0f, 0.0f, 0.0f, 1.0f);
    /* 輪廓：先畫大一圈的深色 */
    DrawRing(c, r - w - o, r + o, 0.0f, 180.0f, 24, MAGNET_DARK);
    for (int side = -1; side <= 1; side += 2) {
        float lx = side < 0 ? -r : r - w;
        DrawRectangleRec((Rectangle){ lx - o, tip - o, w + 2.0f * o, cy - tip + o }, MAGNET_DARK);
    }
    DrawRing(c, r - w, r, 0.0f, 180.0f, 24, MAGNET);
    DrawRing(c, r - w + 1.5f, r - w + 3.5f, 90.0f, 170.0f, 12, MAGNET_LIGHT);   /* 反光 */
    for (int side = -1; side <= 1; side += 2) {
        float lx = side < 0 ? -r : r - w;
        DrawRectangleRec((Rectangle){ lx, leg, w, cy - leg + 0.5f }, MAGNET);
        DrawRectangleRec((Rectangle){ lx, tip, w, leg - tip }, STEEL);
        DrawRectangleRec((Rectangle){ lx, leg - 1.5f, w, 1.5f }, STEEL_DARK);
        if (side < 0) {
            DrawRectangleRec((Rectangle){ lx + 1.5f, leg + 1.0f, 2.0f, cy - leg - 1.0f }, MAGNET_LIGHT);
            DrawRectangleRec((Rectangle){ lx + 1.5f, tip + 1.0f, 2.0f, leg - tip - 3.5f }, WHITE);
        }
    }
}

/* 盾牌外框上的點，第 0 個是中心，最後一個和第 1 個相同，可直接給 DrawTriangleFan */
#define SHIELD_POINTS 32
static void shield_outline(Vector2 *pts, float s)
{
    Vector2 half[16];
    int n = 0;
    for (int i = 0; i <= 4; i++) {                  /* 上緣：中間略低，兩角翹起 */
        float u = (float)i / 4.0f;
        half[n++] = (Vector2){ 12.0f * u, -12.0f - 2.0f * u * u };
    }
    for (int i = 0; i <= 10; i++) {                 /* 側邊往下彎到底部尖端 */
        float t = (float)i / 10.0f, a = 1.0f - t;
        half[n++] = (Vector2){ 12.0f * a * a + 2.0f * a * t * 12.0f,
                               0.0f * a * a + 2.0f * a * t * 10.0f + 16.0f * t * t };
    }
    pts[0] = (Vector2){ 0.0f, 0.0f };
    int k = 1;
    for (int i = 0; i < n; i++) pts[k++] = (Vector2){ half[i].x * s, (half[i].y - 1.0f) * s + 1.0f };
    for (int i = n - 2; i >= 1; i--) pts[k++] = (Vector2){ -half[i].x * s, (half[i].y - 1.0f) * s + 1.0f };
    pts[k] = pts[1];
}

/* 綠色盾牌，中間一片白色葉子 */
static void draw_shield_badge(void)
{
    Vector2 pts[SHIELD_POINTS];
    shield_outline(pts, 1.17f);
    DrawTriangleFan(pts, SHIELD_POINTS, SHIELD_DARK);
    shield_outline(pts, 1.0f);
    DrawTriangleFan(pts, SHIELD_POINTS, SHIELD);
    shield_outline(pts, 0.74f);
    DrawTriangleFan(pts, SHIELD_POINTS, SHIELD_LIGHT);
    shield_outline(pts, 0.6f);
    DrawTriangleFan(pts, SHIELD_POINTS, SHIELD);

    /* 葉子：兩條弧線圍起來，加一條葉脈 */
    Vector2 a = { -4.5f, 7.0f }, b = { 4.5f, -6.0f };
    Vector2 d = { b.x - a.x, b.y - a.y };
    Vector2 nrm = { -d.y / 15.8f, d.x / 15.8f };
    Vector2 leaf[2 + 2 * 9];
    int k = 0;
    leaf[k++] = (Vector2){ (a.x + b.x) / 2.0f, (a.y + b.y) / 2.0f };
    for (int i = 0; i <= 8; i++) {
        float t = (float)i / 8.0f, bulge = 4.2f * sinf(PI * t);
        leaf[k++] = (Vector2){ a.x + d.x * t + nrm.x * bulge, a.y + d.y * t + nrm.y * bulge };
    }
    for (int i = 7; i >= 0; i--) {
        float t = (float)i / 8.0f, bulge = 4.2f * sinf(PI * t);
        leaf[k++] = (Vector2){ a.x + d.x * t - nrm.x * bulge, a.y + d.y * t - nrm.y * bulge };
    }
    leaf[k++] = leaf[1];
    DrawTriangleFan(leaf, k, RAYWHITE);
    DrawLineEx((Vector2){ a.x - 1.5f, a.y + 2.0f }, b, 1.2f, SHIELD);

    /* 左上的反光 */
    DrawLineEx((Vector2){ -8.5f, -9.5f }, (Vector2){ -8.5f, 0.0f }, 1.6f, Fade(WHITE, 0.7f));
}

/* 道具圖示：磁鐵與護盾，(x, y) 是中心 */
static void draw_item_icon(ItemType type, float x, float y, float scale)
{
    rlPushMatrix();
    rlTranslatef(x, y, 0.0f);
    rlScalef(scale, scale, 1.0f);
    if (type == ITEM_MAGNET) draw_magnet();
    else draw_shield_badge();
    rlPopMatrix();
}

/* 中飛行障礙（烏鴉，可蹲可跳）；其餘飛行障礙是低飛的蜜蜂，要跳 */
static bool flies_mid(const Obstacle *o)
{
    return o->type == OBSTACLE_FLYING && o->floor_y - (o->y + o->h) >= FLYING_MID;
}

/* B 把障礙炸成粒子時，粒子的顏色 */
static Color obstacle_color(const Obstacle *o)
{
    switch (o->type) {
    case OBSTACLE_WALL:       return STONE;
    case OBSTACLE_SPIKE:
    case OBSTACLE_TRAP_BELOW:
    case OBSTACLE_TRAP_ABOVE: return THORN;
    case OBSTACLE_FLYING:     return flies_mid(o) ? CROW : BEE;
    case OBSTACLE_HANGING:    return VINE;
    default:                  return WOOD;    /* 樹樁、樹枝 */
    }
}

/* 0 到 1 的固定亂數，同一個 n 每次都一樣 */
static float hash01(unsigned n)
{
    n ^= n >> 16;
    n *= 0x7feb352dU;
    n ^= n >> 15;
    n *= 0x846ca68bU;
    n ^= n >> 16;
    return (float)(n & 0xFFFFFFu) / 16777216.0f;
}

static int clamp_int(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

/* B 把障礙變成金幣時，障礙炸成粒子往四周散開並淡出（方塊版，M4 換成正式的特效）。
 * 粒子的位置都由炸開後的時間算出來，邏輯不用存每一顆。 */
static void draw_shatter(const Obstacle *o, int slot, Color color)
{
    int   cols = clamp_int((int)(o->w / 10.0f), 2, 6);
    int   rows = clamp_int((int)(o->h / 12.0f), 2, 12);
    float t = o->shatter_time;
    float fade = 1.0f - t / SHATTER_SECONDS;
    float cx = o->x + o->w / 2.0f, cy = o->y + o->h / 2.0f;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            unsigned n = (unsigned)((slot * 16 + r) * 16 + c) * 4u;
            float px = o->x + o->w * ((float)c + 0.5f) / (float)cols;
            float py = o->y + o->h * ((float)r + 0.5f) / (float)rows;
            float dx = px - cx + (hash01(n) - 0.5f) * 24.0f;
            float dy = py - cy + (hash01(n + 1) - 0.5f) * 24.0f;
            float length = sqrtf(dx * dx + dy * dy) + 1.0f;
            float speed = 220.0f + 260.0f * hash01(n + 2);
            float x = px + dx / length * speed * t;
            float y = py + (dy / length * speed - 160.0f) * t + 450.0f * t * t;   /* 先往上炸，再落下 */
            float size = (4.0f + 5.0f * hash01(n + 3)) * (0.4f + 0.6f * fade);
            DrawRectangleRec((Rectangle){ x - size / 2.0f, y - size / 2.0f, size, size }, Fade(color, fade));
        }
    }
}

/* 技能特效（方塊版，M4 換成正式的圖）。B：角色周圍發光；C：殘影與速度線。 */
static void draw_skill_effect(const GameState *g, Box p, Color body)
{
    if (!game_skill_active(g)) return;
    Vector2 center = { p.x + p.w / 2.0f, p.y + p.h / 2.0f };

    if (!game_dashing(g)) {
        float pulse = 44.0f + 4.0f * sinf(g->phase_time * 12.0f);
        DrawCircleV(center, pulse, Fade(body, 0.18f));
        DrawRing(center, pulse - 3.0f, pulse, 0.0f, 360.0f, 32, Fade(body, 0.6f));
        return;
    }

    for (int i = 1; i <= 3; i++) {
        Rectangle ghost = { p.x - 18.0f * (float)i, p.y, p.w, p.h };
        DrawRectangleRec(ghost, Fade(body, 0.3f - 0.08f * (float)i));
    }

    /* 前方的防護罩：從畫面頂端到地面的圓弧，障礙碰到就飛走 */
    enum { SEGMENTS = 32 };
    Vector2 arc[SEGMENTS + 1];
    for (int i = 0; i <= SEGMENTS; i++) {
        float y = GROUND_Y / 2.0f * (1.0f - cosf(PI * (float)i / (float)SEGMENTS));  /* 兩端的點較密，弧線較平滑 */
        arc[i] = (Vector2){ game_dash_shield_x(y), y };
    }
    Vector2 middle = { PLAYER_X + PLAYER_STAND_W / 2.0f, GROUND_Y / 2.0f };
    float   glow = 0.16f + 0.06f * sinf(g->phase_time * 14.0f);
    for (int i = 0; i < SEGMENTS; i++) {
        DrawTriangle(middle, arc[i + 1], arc[i], Fade(body, glow));
        DrawLineEx(arc[i], arc[i + 1], 4.0f, Fade(body, 0.8f));
        Vector2 a = { arc[i].x - 10.0f, arc[i].y }, b = { arc[i + 1].x - 10.0f, arc[i + 1].y };
        DrawLineEx(a, b, 2.0f, Fade(RAYWHITE, 0.7f));
    }
    /* 速度線：每條的高度固定，橫向依距離捲動 */
    for (int i = 0; i < 8; i++) {
        float y = 40.0f + (float)((i * 97) % 380);
        float x = LOGIC_WIDTH - fmodf(g->distance * 1.5f + (float)(i * 173), LOGIC_WIDTH + 120.0f);
        DrawRectangleRec((Rectangle){ x, y, 90.0f, 2.0f }, Fade(MUTED, 0.6f));
    }
}

/* ---- 森林障礙。每個函式畫在 (x, y) 為左上角、w × h 的範圍裡，撞飛時由外面加上旋轉 ---- */

static void draw_stump(float x, float y, float w, float h)
{
    float top = y + 4.0f, bottom = y + h;
    /* 樹根往兩邊張開 */
    DrawTriangle((Vector2){ x + 5.0f, bottom - 10.0f }, (Vector2){ x - 2.0f, bottom }, (Vector2){ x + 9.0f, bottom },
                 WOOD_DARK);
    DrawTriangle((Vector2){ x + w - 5.0f, bottom - 10.0f }, (Vector2){ x + w - 9.0f, bottom },
                 (Vector2){ x + w + 2.0f, bottom }, WOOD_DARK);
    DrawRectangleRec((Rectangle){ x + 2.0f, top, w - 4.0f, bottom - top }, WOOD);
    DrawRectangleRec((Rectangle){ x + w - 8.0f, top, 6.0f, bottom - top }, WOOD_DARK);   /* 背光的一側 */
    for (float bx = x + 7.0f; bx < x + w - 12.0f; bx += 8.0f)                          /* 樹皮紋路 */
        DrawRectangleRec((Rectangle){ bx, top + 9.0f, 2.0f, h - 18.0f }, WOOD_DARK);
    /* 切面和年輪 */
    Vector2 c = { x + w / 2.0f, top };
    DrawEllipseV(c, w / 2.0f - 1.0f, 4.5f, WOOD_DARK);
    DrawEllipseV(c, w / 2.0f - 2.5f, 3.5f, WOOD_LIGHT);
    DrawEllipseV(c, w / 4.0f, 2.0f, WOOD);
    DrawEllipseV(c, w / 9.0f, 1.0f, WOOD_LIGHT);
}

static void draw_stone(float x, float y, float w, float h)
{
    DrawRectangleRounded((Rectangle){ x, y + 2.0f, w, h - 2.0f }, 0.6f, 8, STONE_DARK);
    DrawRectangleRounded((Rectangle){ x, y + 2.0f, w - 5.0f, h - 7.0f }, 0.6f, 8, STONE);
    DrawEllipseV((Vector2){ x + w * 0.3f, y + h * 0.32f }, w * 0.12f, h * 0.08f, STONE_LIGHT);
    DrawLineEx((Vector2){ x + w * 0.62f, y + h * 0.48f }, (Vector2){ x + w * 0.46f, y + h * 0.68f }, 1.5f, STONE_DARK);
    DrawEllipseV((Vector2){ x + w * 0.45f, y + 5.0f }, w * 0.4f, 4.0f, MOSS);   /* 頂上的青苔 */
}

/* 蜜蜂：低飛，要跳。頭朝左，迎面飛來；t 讓翅膀拍動 */
static void draw_bee(float x, float y, float w, float h, float t)
{
    float cx = x + w / 2.0f + 2.0f, cy = y + h / 2.0f + 3.0f;
    float rx = 15.0f, ry = 10.0f;
    float flap = fabsf(sinf(t));

    for (int k = 0; k < 2; k++) {               /* 翅膀在身體後面 */
        Vector2 wing = { cx + 4.0f * (float)k - 2.0f, cy - ry - 2.0f * flap };
        DrawEllipseV(wing, 8.0f, 3.0f + 6.0f * flap, WING_EDGE);
        DrawEllipseV(wing, 6.5f, 2.0f + 5.0f * flap, WING);
    }
    DrawTriangle((Vector2){ cx + rx - 2.0f, cy - 3.0f }, (Vector2){ cx + rx - 2.0f, cy + 3.0f },
                 (Vector2){ cx + rx + 6.0f, cy }, BEE_STRIPE);           /* 尾針 */
    DrawEllipseV((Vector2){ cx, cy }, rx + 1.5f, ry + 1.5f, BEE_STRIPE);
    DrawEllipseV((Vector2){ cx, cy }, rx, ry, BEE);
    for (int k = 0; k < 2; k++) {               /* 條紋：高度跟著橢圓的輪廓 */
        float sx = cx - 3.0f + 8.0f * (float)k;
        float dx = (sx + 2.0f - cx) / rx;
        float half = ry * sqrtf(fmaxf(0.0f, 1.0f - dx * dx));
        DrawRectangleRec((Rectangle){ sx, cy - half, 4.0f, 2.0f * half }, BEE_STRIPE);
    }
    Vector2 head = { cx - rx - 2.0f, cy - 1.0f };
    DrawLineEx((Vector2){ head.x, head.y - 6.0f }, (Vector2){ head.x - 5.0f, head.y - 12.0f }, 1.5f, BEE_STRIPE);
    DrawCircleV(head, 7.5f, BEE_STRIPE);
    DrawCircleV((Vector2){ head.x - 2.5f, head.y - 2.0f }, 2.2f, RAYWHITE);
}

/* 烏鴉：中飛，可蹲可跳。頭朝左；t 讓翅膀上下拍 */
static void draw_crow(float x, float y, float w, float h, float t)
{
    float cx = x + w / 2.0f, cy = y + h / 2.0f + 2.0f;
    float flap = sinf(t);

    DrawTriangle((Vector2){ cx + 9.0f, cy }, (Vector2){ cx + 23.0f, cy - 6.0f }, (Vector2){ cx + 23.0f, cy + 6.0f },
                 CROW);                                                  /* 尾巴 */
    DrawEllipseV((Vector2){ cx + 2.0f, cy + 1.0f }, 14.0f, 8.5f, CROW);
    DrawCircleV((Vector2){ cx - 11.0f, cy - 3.0f }, 7.5f, CROW);
    DrawTriangle((Vector2){ cx - 16.0f, cy - 6.0f }, (Vector2){ cx - 16.0f, cy }, (Vector2){ cx - 23.0f, cy - 2.0f },
                 BEAK);
    DrawCircleV((Vector2){ cx - 13.0f, cy - 5.0f }, 2.2f, RAYWHITE);
    DrawCircleV((Vector2){ cx - 13.5f, cy - 5.0f }, 1.1f, BLACK);
    DrawTriangle((Vector2){ cx - 5.0f, cy - 1.0f }, (Vector2){ cx + 10.0f, cy - 1.0f },
                 (Vector2){ cx + 6.0f, cy - 1.0f - 15.0f * flap }, CROW_LIGHT);   /* 翅膀 */
}

/* 一團雜亂的藤蔓，從 y 垂到 y + h：幾條彎曲的藤，葉子的大小、位置、深淺都不一樣，有些超出左右邊緣。
 * 底部是一團葉子，最低點就是 y + h，要蹲過的高度看得出來。
 * seed 讓每團長得不同；葉子依離頂端的距離決定，捲動時不會變 */
static void draw_vines(float x, float y, float w, float h, unsigned seed)
{
    const int strands = 4;
    float bottom = y + h;
    if (h <= 4.0f) return;

    for (int k = 0; k < strands; k++) {
        unsigned n = seed * 31u + (unsigned)k * 7u;
        float base_x = x + w * (0.15f + 0.7f * (float)k / (float)(strands - 1));
        float phase = 6.28f * hash01(n), amp = 2.0f + 3.0f * hash01(n + 1);
        float end = bottom - 4.0f - 8.0f * hash01(n + 2);
        Color c = k % 2 ? VINE : VINE_DARK;
        Vector2 prev = { base_x + amp * sinf(phase), y };
        for (float sy = y + 8.0f; prev.y < end; sy += 8.0f) {
            float yy = fminf(sy, end);
            Vector2 next = { base_x + amp * sinf(phase + (yy - y) * 0.06f), yy };
            DrawLineEx(prev, next, 3.0f, c);
            prev = next;
        }
    }

    int row = 0;
    for (float ly = y + 4.0f; ly < bottom - 8.0f; ly += 7.0f, row++) {
        unsigned n = seed * 977u + (unsigned)row * 13u;
        int count = 1 + (int)(2.99f * hash01(n));
        for (int i = 0; i < count; i++) {
            unsigned m = n + 1u + (unsigned)i * 3u;
            float lx = x - 4.0f + (w + 8.0f) * hash01(m);
            float r = 2.5f + 3.5f * hash01(m + 1);
            float pick = hash01(m + 2);
            Color c = pick < 0.45f ? LEAF : pick < 0.8f ? LEAF_DARK : VINE;
            DrawEllipseV((Vector2){ lx, ly }, r * 1.3f, r, c);
        }
    }

    for (int i = 0; i < 6; i++) {
        unsigned n = seed * 53u + (unsigned)i * 5u + 9001u;
        float r = 4.0f + 2.0f * hash01(n);
        float lx = x + 2.0f + (w - 4.0f) * ((float)i + 0.5f) / 6.0f + (hash01(n + 1) - 0.5f) * 4.0f;
        float ly = bottom - r - (i % 2 ? 3.0f * hash01(n + 2) : 0.0f);
        DrawEllipseV((Vector2){ lx, ly }, r * 1.25f, r, i % 3 ? LEAF_DARK : LEAF);
    }
}

/* 荊棘：一排紅色的刺，有深色輪廓，尖端可朝上或朝下 */
static void draw_thorns(float x, float w, int count, float tip_y, float base_y)
{
    float tooth = w / (float)count;
    float len = fabsf(base_y - tip_y);
    float toward_base = tip_y < base_y ? 1.0f : -1.0f;
    float tip_len = fminf(len * 0.3f, 10.0f);
    if (len <= 0.0f) return;

    for (int n = 0; n < count; n++) {
        float left = x + tooth * (float)n, mid = left + tooth / 2.0f;
        Vector2 tip = { mid, tip_y };
        DrawTriangle((Vector2){ mid, tip_y - toward_base * 2.0f }, (Vector2){ left - 0.5f, base_y },
                     (Vector2){ left + tooth + 0.5f, base_y }, THORN_DARK);
        DrawTriangle(tip, (Vector2){ left + 1.5f, base_y }, (Vector2){ left + tooth - 1.5f, base_y }, THORN);
        DrawTriangle(tip, (Vector2){ left + 1.5f, base_y }, (Vector2){ mid - 0.5f, base_y }, THORN_LIGHT);
        float half = (tooth / 2.0f - 1.5f) * tip_len / len;
        float ty = tip_y + toward_base * tip_len;
        DrawTriangle(tip, (Vector2){ mid - half, ty }, (Vector2){ mid + half, ty }, THORN_TIP);
    }
}

/* 地上的荊棘底部的一小團葉子 */
static void draw_thorn_base(float x, float w, float base_y)
{
    int count = (int)(w / 8.0f) + 1;
    for (int i = 0; i < count; i++) {
        float lx = x + w * ((float)i + 0.5f) / (float)count;
        DrawEllipseV((Vector2){ lx, base_y - 2.0f }, 5.0f, 3.0f, i % 2 ? LEAF : LEAF_DARK);
    }
}

/* 小尖刺：一團半圓形的紅色荊棘，刺往外放射，刺尖碰到 (x, y, w, h) 的邊。
 * 範圍很小，所以用實心的一團加上深色輪廓，比細細的刺醒目 */
static void draw_bramble(float x, float y, float w, float h)
{
    Vector2 c = { x + w / 2.0f, y + h };
    float rx = w / 2.0f, ry = h;
    for (int pass = 0; pass < 2; pass++) {        /* 先畫深色輪廓，再畫紅色本體 */
        float grow = pass == 0 ? 1.5f : 0.0f;
        Color body = pass == 0 ? THORN_DARK : THORN;
        for (int k = 0; k < 5; k++) {
            float a = (-160.0f + 35.0f * (float)k) * DEG2RAD;
            Vector2 dir = { cosf(a), sinf(a) };
            Vector2 side = { -dir.y, dir.x };
            Vector2 root = { c.x + dir.x * rx * 0.45f, c.y + dir.y * ry * 0.45f };
            Vector2 tip = { c.x + dir.x * (rx + grow), c.y + dir.y * (ry + grow) };
            float half = 3.2f + grow;
            DrawTriangle(tip, (Vector2){ root.x + side.x * half, root.y + side.y * half },
                         (Vector2){ root.x - side.x * half, root.y - side.y * half }, body);
            if (pass == 1) DrawCircleV((Vector2){ tip.x - dir.x * 1.2f, tip.y - dir.y * 1.2f }, 1.1f, THORN_TIP);
        }
        /* 半個橢圓，只畫地面以上 */
        float hx = rx * 0.62f + grow, hy = ry * 0.62f + grow;
        for (int a = 180; a < 360; a += 15) {
            float a0 = (float)a * DEG2RAD, a1 = (float)(a + 15) * DEG2RAD;
            DrawTriangle(c, (Vector2){ c.x + cosf(a0) * hx, c.y + sinf(a0) * hy },
                         (Vector2){ c.x + cosf(a1) * hx, c.y + sinf(a1) * hy }, body);
        }
    }
    DrawEllipseV((Vector2){ c.x - rx * 0.2f, c.y - ry * 0.35f }, 2.5f, 1.6f, THORN_LIGHT);   /* 反光 */
    DrawEllipseV((Vector2){ x + 1.0f, y + h - 1.5f }, 4.0f, 2.0f, LEAF_DARK);
    DrawEllipseV((Vector2){ x + w - 1.0f, y + h - 1.5f }, 4.0f, 2.0f, LEAF);
}

/* 樹枝：浮空橫桿，可蹲可跳 */
/* 範圍很小，用深色輪廓、亮一點的木頭和白色的切面讓它醒目。
 * 下面不長葉子：蹲下時頭頂離樹枝只有幾 px，葉子垂下來會看起來像撞到 */
static void draw_branch(float x, float y, float w, float h)
{
    Vector2 fork = { x + 5.0f, y + 1.0f }, twig = { x + 1.0f, y - 6.0f };
    DrawLineEx(fork, twig, 4.5f, BRANCH_EDGE);                       /* 往上的一小截分岔 */
    DrawLineEx(fork, twig, 2.0f, BRANCH);
    DrawRectangleRounded((Rectangle){ x - 1.5f, y - 1.5f, w + 3.0f, h + 3.0f }, 1.0f, 6, BRANCH_EDGE);
    DrawRectangleRounded((Rectangle){ x, y, w, h }, 1.0f, 6, BRANCH);
    DrawRectangleRec((Rectangle){ x + 2.0f, y + 1.0f, w - 7.0f, 1.5f }, WOOD_LIGHT);   /* 上緣的亮面 */
    DrawEllipseV((Vector2){ x + w - 1.5f, y + h / 2.0f }, 2.0f, h / 2.0f, WOOD_LIGHT); /* 切面 */
    DrawCircleV((Vector2){ x + w - 1.5f, y + h / 2.0f }, 0.8f, WOOD_DARK);

    Vector2 leaves[2] = { { x + w - 7.0f, y - 3.5f }, { twig.x + 1.0f, twig.y - 2.0f } };
    for (int k = 0; k < 2; k++) {
        DrawEllipseV(leaves[k], 5.5f - (float)k, 3.5f - 0.5f * (float)k, VINE_DARK);
        DrawEllipseV(leaves[k], 4.5f - (float)k, 2.5f - 0.5f * (float)k, LEAF);
    }
}

/* 岩壁：一層層不規則的石塊，有些長了青苔。slot 讓每面牆的石塊排法不同 */
static void draw_rock_wall(float x, float y, float w, float h, int slot)
{
    const float row_h = 24.0f;
    DrawRectangleRec((Rectangle){ x, y, w, h }, STONE_DARK);
    for (int row = 0; (float)row * row_h < h; row++) {
        unsigned n = (unsigned)(slot * 64 + row) * 4u + 3001u;
        float ry = y + (float)row * row_h;
        float rh = fminf(row_h, y + h - ry) - 3.0f;
        if (rh < 4.0f) break;
        float split = w * (0.3f + 0.4f * hash01(n));
        Color a = hash01(n + 1) < 0.5f ? STONE : STONE_MID;
        Color b = hash01(n + 2) < 0.5f ? STONE : STONE_MID;
        DrawRectangleRounded((Rectangle){ x + 1.5f, ry + 1.5f, split - 3.0f, rh }, 0.4f, 4, a);
        DrawRectangleRounded((Rectangle){ x + split + 1.5f, ry + 1.5f, w - split - 3.0f, rh }, 0.4f, 4, b);
        DrawRectangleRec((Rectangle){ x + 4.0f, ry + 3.0f, split - 10.0f, 2.0f }, STONE_LIGHT);
        if (hash01(n + 3) < 0.3f)
            DrawEllipseV((Vector2){ x + split + (w - split) / 2.0f, ry + 3.0f }, (w - split) / 2.5f, 3.0f, MOSS);
    }
}

/* 障礙本體，(x, y) 是左上角：平常是 o->x、o->y，撞飛時是旋轉中心座標系裡的 (-w/2, -h/2)。
 * slot 是障礙在陣列裡的位置，用來決定樹樁或石頭這類固定的變化 */
static void draw_obstacle_shape(const GameState *g, const Obstacle *o, int slot, float x, float y)
{
    float unit = o->w / (float)o->count;
    switch (o->type) {
    case OBSTACLE_SMALL:
    case OBSTACLE_LARGE:
        for (int n = 0; n < o->count; n++) {
            float ux = x + unit * (float)n + 1.0f;
            float stone_chance = o->type == OBSTACLE_SMALL ? 0.5f : 0.3f;
            if (hash01((unsigned)(slot * 8 + n) + 4001u) < stone_chance) draw_stone(ux, y, unit - 2.0f, o->h);
            else draw_stump(ux, y, unit - 2.0f, o->h);
        }
        break;
    case OBSTACLE_FLYING:
        for (int n = 0; n < o->count; n++) {
            float ux = x + unit * (float)n;
            if (flies_mid(o)) draw_crow(ux, y, unit, o->h, g->distance / 40.0f + (float)n);
            else draw_bee(ux, y, unit, o->h, g->distance / 10.0f + (float)n);
        }
        break;
    case OBSTACLE_HANGING: draw_vines(x, y, o->w, o->h, (unsigned)slot); break;
    case OBSTACLE_SPIKE:   draw_bramble(x, y, o->w, o->h); break;
    case OBSTACLE_BAR:     draw_branch(x, y, o->w, o->h); break;
    case OBSTACLE_WALL:    draw_rock_wall(x, y, o->w, o->h, slot); break;
    case OBSTACLE_TRAP_BELOW:
    case OBSTACLE_TRAP_ABOVE: {
        if (o->hidden >= 1.0f) break;
        Box b = game_obstacle_box(o);          /* 刺出途中只畫露出的部分 */
        float bx = b.x - o->x + x, by = b.y - o->y + y;
        if (o->type == OBSTACLE_TRAP_BELOW) {
            draw_thorns(bx, b.w, 3, by, by + b.h);
            draw_thorn_base(bx, b.w, by + b.h);
        } else {
            const float teeth = 40.0f;
            float base = by + b.h - teeth;
            draw_vines(bx, by, b.w, base - by + 4.0f, (unsigned)slot + 77u);   /* 上方垂下的藤蔓，刺長在底下 */
            draw_thorns(bx, b.w, 3, by + b.h, base);
        }
        break;
    }
    default: break;
    }
}

/* 被 C 撞飛的障礙：整組繞中心旋轉 */
static void draw_knocked(const GameState *g, const Obstacle *o, int slot)
{
    rlPushMatrix();
    rlTranslatef(o->x + o->w / 2.0f, o->y + o->h / 2.0f, 0.0f);
    rlRotatef(o->angle, 0.0f, 0.0f, 1.0f);
    draw_obstacle_shape(g, o, slot, -o->w / 2.0f, -o->h / 2.0f);
    rlPopMatrix();
}

/* 上層道路：木棧道。木板的接縫只畫畫面裡的部分 */
static void draw_boardwalk(const Road *r)
{
    const float plank = 24.0f, t = ROAD_THICKNESS;
    DrawRectangleRec((Rectangle){ r->x, r->y, r->w, t }, WOOD);
    DrawRectangleRec((Rectangle){ r->x, r->y, r->w, 4.0f }, WOOD_LIGHT);
    DrawRectangleRec((Rectangle){ r->x, r->y + t - 4.0f, r->w, 4.0f }, WOOD_DARK);
    float first = r->x + plank * fmaxf(1.0f, floorf(-r->x / plank));
    for (float px = first; px < fminf(r->x + r->w - 4.0f, (float)LOGIC_WIDTH); px += plank) {
        DrawRectangleRec((Rectangle){ px, r->y + 4.0f, 2.0f, t - 8.0f }, WOOD_DARK);
        DrawCircleV((Vector2){ px - 5.0f, r->y + t / 2.0f }, 1.2f, WOOD_DARK);   /* 釘子 */
    }
    DrawRectangleRec((Rectangle){ r->x, r->y, 3.0f, t }, WOOD_DARK);
    DrawRectangleRec((Rectangle){ r->x + r->w - 3.0f, r->y, 3.0f, t }, WOOD_DARK);
}

/* ---- 森林背景：三層以不同速度捲動，越遠越慢。全部由 distance 算出來，暫停時一起停下 ---- */

/* 三角波，0 到 1 到 0，週期 1 */
static float tri_wave(float x)
{
    float f = x - floorf(x);
    return 1.0f - fabsf(2.0f * f - 1.0f);
}

/* 填滿一條稜線到 bottom 之下。ridge 傳回世界座標 wx 的稜線高度（Y） */
static void draw_ridge(float scroll, float bottom, float (*ridge)(float), Color color)
{
    const float step = 6.0f;
    float start = -fmodf(scroll, step);        /* 取樣點固定在世界座標上，捲動時稜線不會抖 */
    for (float x = start; x < LOGIC_WIDTH; x += step) {
        float y0 = ridge(x + scroll), y1 = ridge(x + step + scroll);
        DrawTriangle((Vector2){ x, y0 }, (Vector2){ x, bottom }, (Vector2){ x + step, bottom }, color);
        DrawTriangle((Vector2){ x, y0 }, (Vector2){ x + step, bottom }, (Vector2){ x + step, y1 }, color);
    }
}

static float mountain_ridge(float wx)    /* 尖的山峰 */
{
    return 300.0f - 95.0f * tri_wave(wx / 330.0f) - 45.0f * tri_wave(wx / 137.0f + 0.3f)
           - 4.0f * sinf(wx * 0.05f);
}

static float hill_ridge(float wx)        /* 圓的山丘 */
{
    return 330.0f - 30.0f * sinf(wx * 0.006f) - 18.0f * sinf(wx * 0.017f + 1.0f)
           - 6.0f * sinf(wx * 0.045f + 2.0f);
}

static void draw_cloud(float x, float y, float s)
{
    Color c = CLOUD;       /* 不透明，重疊的地方才不會有接縫 */
    DrawCircleV((Vector2){ x, y }, 16.0f * s, c);
    DrawCircleV((Vector2){ x + 20.0f * s, y - 9.0f * s }, 20.0f * s, c);
    DrawCircleV((Vector2){ x + 42.0f * s, y }, 15.0f * s, c);
    DrawRectangleRec((Rectangle){ x, y, 42.0f * s, 16.0f * s }, c);
}

/* 針葉樹：樹幹加上三層三角形。(x, base) 是樹幹底部中間 */
static void draw_pine(float x, float base, float h, float w, Color color)
{
    DrawRectangleRec((Rectangle){ x - w * 0.08f, base - h * 0.25f, w * 0.16f, h * 0.25f }, TRUNK);
    for (int tier = 0; tier < 3; tier++) {
        float bottom = base - h * (0.15f + 0.25f * (float)tier);
        float top = bottom - h * 0.45f;
        float half = w * (0.5f - 0.12f * (float)tier);
        DrawTriangle((Vector2){ x, top }, (Vector2){ x - half, bottom }, (Vector2){ x + half, bottom }, color);
    }
}

/* 依世界座標分格，每格用固定亂數決定內容。tile 是格子的編號，sx 是格子左邊在畫面上的 X；
 * margin 讓畫面兩邊外面的格子也畫到，寬的東西才不會突然出現 */
#define FOR_EACH_TILE(scroll, size, margin, tile, sx)                                   \
    for (int tile = (int)floorf(((scroll) - (margin)) / (size));                        \
         (sx = (float)tile * (size) - (scroll)) < LOGIC_WIDTH + (margin); tile++)

static void draw_background(const GameState *g)
{
    float d = g->distance;
    float sx;

    DrawRectangleGradientV(0, 0, LOGIC_WIDTH, (int)GROUND_Y, SKY_TOP, SKY_BOTTOM);

    /* 雲：最遠，幾乎不動 */
    FOR_EACH_TILE(d * 0.03f, 300.0f, 120.0f, tile, sx) {
        unsigned n = (unsigned)tile * 7u + 11u;
        if (hash01(n) < 0.35f) continue;
        draw_cloud(sx + 200.0f * hash01(n + 1), 70.0f + 110.0f * hash01(n + 2), 0.7f + 0.6f * hash01(n + 3));
    }

    draw_ridge(d * 0.06f, GROUND_Y, mountain_ridge, MOUNTAIN);
    draw_ridge(d * 0.12f, GROUND_Y, hill_ridge, HILL);

    /* 樹林：兩排針葉樹，後排淡、前排深，底下填滿，不會露出天空 */
    const float back = 0.25f, front = 0.35f;
    FOR_EACH_TILE(d * back, 26.0f, 40.0f, tile, sx) {
        unsigned n = (unsigned)tile * 5u + 101u;
        draw_pine(sx + 10.0f * hash01(n), 402.0f, 70.0f + 40.0f * hash01(n + 1), 40.0f + 12.0f * hash01(n + 2),
                  TREE_BACK);
    }
    DrawRectangle(0, 390, LOGIC_WIDTH, (int)GROUND_Y - 390, TREE_BACK);
    FOR_EACH_TILE(d * front, 38.0f, 40.0f, tile, sx) {
        unsigned n = (unsigned)tile * 5u + 503u;
        if (hash01(n + 3) < 0.25f) continue;
        draw_pine(sx + 14.0f * hash01(n), 420.0f, 60.0f + 45.0f * hash01(n + 1), 38.0f + 14.0f * hash01(n + 2),
                  TREE_FRONT);
    }
    DrawRectangle(0, 412, LOGIC_WIDTH, (int)GROUND_Y - 412, TREE_FRONT);

    /* 草叢：最近的一層，矮矮的，不擋到障礙 */
    FOR_EACH_TILE(d * 0.6f, 140.0f, 80.0f, tile, sx) {
        unsigned n = (unsigned)tile * 9u + 907u;
        if (hash01(n) < 0.3f) continue;
        float x = sx + 60.0f * hash01(n + 1), s = 0.7f + 0.5f * hash01(n + 2);
        DrawCircleV((Vector2){ x, GROUND_Y - 2.0f }, 16.0f * s, BUSH);
        DrawCircleV((Vector2){ x + 18.0f * s, GROUND_Y - 10.0f * s }, 18.0f * s, BUSH);
        DrawCircleV((Vector2){ x + 38.0f * s, GROUND_Y - 2.0f }, 15.0f * s, BUSH);
        DrawCircleV((Vector2){ x + 13.0f * s, GROUND_Y - 18.0f * s }, 7.0f * s, BUSH_LIGHT);
    }
}

/* 地面：上面一層草，下面是泥土和小石頭，和障礙同速捲動 */
static void draw_ground(const GameState *g)
{
    float d = g->distance;
    float sx;
    int top = (int)GROUND_Y;

    DrawRectangleGradientV(0, top, LOGIC_WIDTH, LOGIC_HEIGHT - top, DIRT, DIRT_DARK);

    /* 泥土裡的小石頭和深色斑點 */
    FOR_EACH_TILE(d, 56.0f, 20.0f, tile, sx) {
        unsigned n = (unsigned)tile * 13u + 1301u;
        float px = sx + 40.0f * hash01(n), py = GROUND_Y + 26.0f + 60.0f * hash01(n + 1);
        if (hash01(n + 2) < 0.7f) {
            float r = 2.5f + 3.0f * hash01(n + 3);
            DrawEllipseV((Vector2){ px, py + 1.0f }, r * 1.4f, r, DIRT_DARK);
            DrawEllipseV((Vector2){ px, py }, r * 1.4f, r, PEBBLE);
        }
        DrawRectangleRec((Rectangle){ sx + 50.0f * hash01(n + 4), GROUND_Y + 20.0f + 70.0f * hash01(n + 5),
                                      4.0f, 3.0f }, DIRT_DARK);
    }

    /* 草皮與草尖。草尖稍微高出地面，腳踩在草裡 */
    DrawRectangle(0, top, LOGIC_WIDTH, 10, GRASS);
    DrawRectangle(0, top + 10, LOGIC_WIDTH, 3, GRASS_DARK);
    FOR_EACH_TILE(d, 10.0f, 10.0f, tile, sx) {
        unsigned n = (unsigned)tile * 3u + 1709u;
        float h = 3.0f + 4.0f * hash01(n);
        Color c = hash01(n + 1) < 0.5f ? GRASS : GRASS_DARK;
        DrawTriangle((Vector2){ sx, GROUND_Y + 2.0f }, (Vector2){ sx + 3.0f, GROUND_Y - h },
                     (Vector2){ sx + 6.0f, GROUND_Y + 2.0f }, c);
    }
}

/* ---- 玩家方塊的動畫：起跳拉長、空中傾斜、落地壓扁、揚起灰塵、跑步彈跳 ---- */

static const Color DUST = { 238, 232, 216, 255 };

/* 寬、高的倍數。起跳時一瞬間拉長變窄，很快收回；空中依速度微微拉長，最高點恢復原狀；
 * 落地時壓扁變寬，再稍微彈高一點才停下。落得越快壓得越扁 */
static Vector2 player_squash(const Player *pl)
{
    float stretch = 0.22f * expf(-pl->jump_time * 12.0f);
    if (!pl->on_ground) stretch += 0.10f * fminf(fabsf(pl->vy) / JUMP_SPEED, 1.0f);

    float t = pl->land_time;
    float squash = 0.3f * fminf(pl->land_speed / JUMP_SPEED, 1.3f) * expf(-t * 16.0f) * cosf(t * 32.0f);

    return (Vector2){ 1.0f - 0.7f * stretch + 0.8f * squash, 1.0f + stretch - squash };
}

/* 起跳時腳下噴出一小團灰塵，落地時往前後兩邊揚起。灰塵留在地上，跟著地面往左捲走 */
static void draw_dust(const GameState *g)
{
    const Player *pl = &g->player;
    const float life = 0.35f;
    float cx = PLAYER_X + PLAYER_STAND_W / 2.0f;

    if (pl->jump_time < life) {
        float t = pl->jump_time / life, drift = g->speed * pl->jump_time;
        for (int i = 0; i < 4; i++) {
            float x = cx - 12.0f + 8.0f * (float)i - drift - 18.0f * t;
            float y = pl->jump_y - 2.0f - (4.0f + 3.0f * (float)(i % 2)) * t;
            float r = (3.0f + (float)(i % 2)) * (1.0f - 0.4f * t);
            DrawCircleV((Vector2){ x, y }, r, Fade(DUST, 0.8f * (1.0f - t)));
        }
    }

    if (pl->land_time < life && pl->land_speed > JUMP_SPEED * 0.3f) {
        float t = pl->land_time / life, drift = g->speed * pl->land_time;
        float power = fminf(pl->land_speed / JUMP_SPEED, 1.3f);
        for (int i = 0; i < 6; i++) {
            float side = i % 2 ? 1.0f : -1.0f, k = (float)(i / 2);
            float x = cx + side * (14.0f + 8.0f * k + 36.0f * power * t) - drift;
            float y = pl->land_y - 3.0f - (5.0f + 4.0f * k) * power * t * (2.0f - t);
            float r = (3.0f + k) * (1.0f - 0.4f * t);
            DrawCircleV((Vector2){ x, y }, r, Fade(DUST, 0.85f * (1.0f - t)));
        }
    }
}

/* 方塊、眼睛和頭帶一起伸縮、傾斜。底部中間固定，伸縮時腳不會離地 */
static void draw_player_block(const GameState *g, Box p, Color body)
{
    const Player *pl = &g->player;
    Vector2 s = player_squash(pl);
    /* 空中往前後傾：往上時抬頭，往下時低頭 */
    float angle = pl->on_ground ? 0.0f : fmaxf(-1.0f, fminf(pl->vy / JUMP_SPEED, 1.0f)) * 8.0f;
    /* 跑步時每一步彈一下 */
    float bob = pl->on_ground ? -fabsf(sinf(g->distance / 16.0f)) * 1.5f : 0.0f;
    float bottom = p.y + p.h + bob;

    rlPushMatrix();
    rlTranslatef(p.x + p.w / 2.0f, bottom - p.h * s.y / 2.0f, 0.0f);
    rlRotatef(angle, 0.0f, 0.0f, 1.0f);
    rlScalef(s.x, s.y, 1.0f);
    float x = -p.w / 2.0f, y = -p.h / 2.0f;
    DrawRectangleRec((Rectangle){ x, y, p.w, p.h }, body);
    DrawRectangleRec((Rectangle){ x + p.w - 14.0f, y + 8.0f, 6.0f, 6.0f }, RAYWHITE);
    int worn = g->progress.accessory_selected;
    if (worn != ACCESSORY_NONE) {
        Color band = ACCESSORIES[worn].color;
        if (body.a < 255) band = Fade(band, 0.35f);    /* 無敵閃爍時和身體一起變淡 */
        draw_headband(x, y, p.w, 1.0f, band, g->distance / 300.0f);
    }
    rlPopMatrix();
}

static void draw_world(const GameState *g)
{
    draw_background(g);
    draw_ground(g);

    for (int i = 0; i < MAX_ROADS; i++) {
        const Road *r = &g->roads[i];
        if (!r->active) continue;
        draw_boardwalk(r);
    }

    for (int i = 0; i < MAX_COINS; i++) {
        if (g->coins[i].active) draw_field_coin(g, &g->coins[i]);
    }

    for (int i = 0; i < MAX_OBSTACLES; i++) {
        const Obstacle *o = &g->obstacles[i];
        if (!o->active) continue;
        if (o->knocked) {
            draw_knocked(g, o, i);
        } else if (o->shattered) {
            draw_shatter(o, i, obstacle_color(o));
        } else {
            draw_obstacle_shape(g, o, i, o->x, o->y);
            if (o->type == OBSTACLE_WALL) draw_wall_key(g, o);
        }
    }

    for (int i = 0; i < MAX_ITEMS; i++) {
        const Item *item = &g->items[i];
        if (!item->active) continue;
        /* 上下浮動，後面有一圈會呼吸的光，比較像可以撿的東西 */
        float bob = sinf(g->distance / 40.0f) * 3.0f;
        float pulse = 0.5f + 0.5f * sinf(g->distance / 25.0f);
        Vector2 at = { item->x, item->y + bob };
        DrawCircleV(at, 21.0f + 2.0f * pulse, Fade(ITEM_GLOW, 0.4f + 0.2f * pulse));
        draw_item_icon(item->type, at.x, at.y, 1.0f);
    }

    Box p = game_player_box(g);
    Color body = CHARACTERS[g->progress.character_selected].color;
    draw_skill_effect(g, p, body);
    draw_dust(g);
    if (g->invincible_time > 0.0f && (int)(g->phase_time * 15.0f) % 2 == 0) body = Fade(body, 0.35f);
    draw_player_block(g, p, body);

    Vector2 center = { p.x + p.w / 2.0f, p.y + p.h / 2.0f };
    if (g->shield_ready) {
        /* 護盾泡泡：淡色填滿、深色外框、左上一道反光，邊緣微微閃動 */
        float shimmer = 0.5f + 0.5f * sinf(g->distance / 20.0f);
        DrawCircleV(center, 36.0f, Fade(SHIELD_LIGHT, 0.22f));
        DrawRing(center, 32.5f, 36.5f, 0.0f, 360.0f, 48, Fade(SHIELD, 0.75f + 0.25f * shimmer));
        DrawRing(center, 36.5f, 38.0f, 0.0f, 360.0f, 48, SHIELD_DARK);
        DrawRing(center, 26.0f, 29.0f, 200.0f, 250.0f, 12, Fade(WHITE, 0.8f));
        DrawCircleV((Vector2){ center.x - 12.0f, center.y - 25.0f }, 1.8f, Fade(WHITE, 0.8f));
    }
}

/* 能量條，只有選用有技能的角色（B、C）時才顯示。集氣時顯示能量，發動後顯示剩餘時間。 */
static void draw_skill_bar(const GameState *g)
{
    CharacterId who = g->progress.character_selected;
    float seconds = game_skill_seconds(who);
    if (seconds <= 0.0f) return;

    const CharacterInfo *c = &CHARACTERS[who];
    const int w = 220, h = 12, x = (LOGIC_WIDTH - w) / 2, y = 44;
    bool  active = game_skill_active(g);
    float fill = active ? g->skill_time / seconds : g->skill_energy;
    bool  blink = active && (int)(g->phase_time * 8.0f) % 2 == 0;

    if (active) text_center(TextFormat("%s!", c->skill_name), 18, 20, blink ? ACCENT : INK);
    else text_center(TextFormat("%s  %d%%", c->skill_name, (int)(g->skill_energy * 100.0f)), 20, 16, MUTED);
    DrawRectangle(x - 2, y - 2, w + 4, h + 4, MUTED);
    DrawRectangle(x, y, w, h, GROUND);
    DrawRectangle(x, y, (int)((float)w * fill), h, blink ? Fade(c->color, 0.6f) : c->color);
}

static void draw_hud(const GameState *g)
{
    draw_wallet(g);
    draw_skill_bar(g);

    /* 道具狀態：磁鐵剩餘時間、護盾 */
    int x = 34;
    if (g->magnet_time > 0.0f) {
        draw_item_icon(ITEM_MAGNET, (float)x, 78.0f, 0.8f);
        DrawRectangle(x + 20, 72, 80, 10, GROUND);
        DrawRectangle(x + 20, 72, (int)(80.0f * g->magnet_time / MAGNET_SECONDS), 10, MAGNET);
        x += 120;
    }
    if (g->shield_ready) draw_item_icon(ITEM_SHIELD, (float)x, 76.0f, 0.8f);

    /* 剛過里程碑時分數閃爍 */
    bool recent = g->score >= MILESTONE_METERS && g->score % MILESTONE_METERS < 10;
    bool blink = recent && g->phase == PHASE_PLAYING && (int)(g->phase_time * 8.0f) % 2 == 0;
    text_right(TextFormat("%d m", g->score), LOGIC_WIDTH - 24, 20, 30, blink ? ACCENT : INK);
    text_right(TextFormat("BEST %d m", g->progress.high_score), LOGIC_WIDTH - 24, 56, 20, MUTED);
}

static void draw_menu(const GameState *g)
{
    static const char *labels[MENU_COUNT] = {
        [MENU_START]     = "START",
        [MENU_CHARACTER] = "CHARACTERS",
        [MENU_SHOP]      = "SHOP",
        [MENU_HELP]      = "HOW TO PLAY",
        [MENU_QUIT]      = "QUIT",
    };

    draw_wallet(g);
    text_right(TextFormat("BEST %d m", g->progress.high_score), LOGIC_WIDTH - 24, 24, 20, MUTED);
    text_center("RUNNER", 80, 80, INK);

    for (int i = 0; i < MENU_COUNT; i++) {
        bool selected = i == g->menu_cursor;
        int y = 210 + i * 52;
        if (selected) DrawRectangle(LOGIC_WIDTH / 2 - 150, y - 9, 300, 46, PLAYER);
        text_center(labels[i], y, 30, selected ? RAYWHITE : INK);
    }
    text_center("UP / DOWN: select     ENTER or SPACE: confirm", 480, 20, INK);
}

static const char *character_status(const GameState *g, int id)
{
    if (id == (int)g->progress.character_selected) return "In use";
    if (g->progress.characters_unlocked & (1u << id)) return "Owned";
    if (shop_can_unlock(g, (CharacterId)id)) return "Ready!";
    return TextFormat("Reach %d m", shop_unlock_meters((CharacterId)id));
}

/* 解鎖動畫的進度：0 剛按下，1 播完。沒有在播回傳 1 */
static float unlock_progress(const GameState *g, int id)
{
    return 1.0f - g->unlock_fade[id] / UNLOCK_FADE_SECONDS;
}

/* 暗色遮罩的濃度：未解鎖是 1；解鎖時先停一下讓鎖打開，再淡出到 0 */
static float lock_shade(const GameState *g, int id)
{
    if (!(g->progress.characters_unlocked & (1u << id))) return 1.0f;
    float t = unlock_progress(g, id);
    const float open = 0.3f;    /* 前 30% 的時間打開鎖 */
    return t < open ? 1.0f : 1.0f - (t - open) / (1.0f - open);
}

/* 鎖頭，(x, y) 是鎖身上緣的中心。open 0 到 1：鎖環往上抬開。ready 時鎖身是金色並發光 */
static void draw_lock(float x, float y, float open, float alpha, bool ready, float time)
{
    const float body_w = 36.0f, body_h = 28.0f, ring_r = 12.0f, ring_w = 5.0f;
    Color body = ready ? COIN : (Color){ 226, 232, 240, 255 };
    Color edge = ready ? COIN_EDGE : MUTED;
    if (ready) {
        float pulse = 0.5f + 0.5f * sinf(time * 5.0f);
        DrawCircleV((Vector2){ x, y + 4.0f }, 30.0f + 4.0f * pulse, Fade(COIN, (0.15f + 0.2f * pulse) * alpha));
    }
    /* 鎖環：上半圓加兩根腳，打開時整個往上抬，右腳離開鎖身 */
    float lift = 12.0f * open;
    float ring_y = y - 6.0f - lift;
    Color ring = Fade(edge, alpha);
    DrawRing((Vector2){ x, ring_y }, ring_r - ring_w, ring_r, 180.0f, 360.0f, 16, ring);
    DrawRectangleRec((Rectangle){ x - ring_r, ring_y, ring_w, 6.0f + lift }, ring);
    DrawRectangleRec((Rectangle){ x + ring_r - ring_w, ring_y, ring_w, 6.0f }, ring);
    Rectangle box = { x - body_w / 2.0f, y, body_w, body_h };
    DrawRectangleRec(box, Fade(body, alpha));
    DrawRectangleLinesEx(box, 2.0f, Fade(edge, alpha));
    DrawCircleV((Vector2){ x, y + 11.0f }, 4.0f, Fade(INK, alpha));   /* 鑰匙孔 */
    DrawRectangleRec((Rectangle){ x - 1.5f, y + 12.0f, 3.0f, 9.0f }, Fade(INK, alpha));
}

/* 預覽框：M4 換成角色的跑步動畫。lock 為 true 時（角色畫面），未解鎖的角色蓋上暗色遮罩，右上角有鎖 */
static void draw_preview(const GameState *g, int id, int accessory, bool lock, Rectangle frame)
{
    const CharacterInfo *c = &CHARACTERS[id];
    DrawRectangleRec(frame, RAYWHITE);
    DrawRectangleLinesEx(frame, 2.0f, MUTED);
    float floor = frame.y + frame.height - 40.0f;
    DrawRectangleRec((Rectangle){ frame.x + 2.0f, floor, frame.width - 4.0f, 38.0f }, GROUND);

    /* 站立外觀放大 2 倍 */
    float w = PLAYER_STAND_W * 2.0f, h = PLAYER_STAND_H * 2.0f;
    float x = frame.x + (frame.width - w) / 2.0f;
    DrawRectangleRec((Rectangle){ x, floor - h, w, h }, c->color);
    DrawRectangleRec((Rectangle){ x + w - 28.0f, floor - h + 16.0f, 12.0f, 12.0f }, RAYWHITE);
    if (accessory != ACCESSORY_NONE)
        draw_headband(x, floor - h, w, 2.0f, ACCESSORIES[accessory].color, g->phase_time);

    float shade = lock ? lock_shade(g, id) : 0.0f;
    if (shade <= 0.0f) return;
    DrawRectangleRec(frame, Fade(BLACK, 0.55f * shade));
    bool locked = !(g->progress.characters_unlocked & (1u << id));
    float open = locked ? 0.0f : fminf(unlock_progress(g, id) / 0.3f, 1.0f);
    draw_lock(frame.x + frame.width - 40.0f, frame.y + 30.0f, open, shade,
              locked && shop_can_unlock(g, (CharacterId)id), g->phase_time);
    if (!locked) text_center_in("UNLOCKED!", frame, 40, Fade(COIN, shade));
}

static void draw_characters(const GameState *g)
{
    const int list_x = 60, list_w = 330;
    const int info_x = 430, info_w = 470;
    int cursor = g->character_cursor;
    const CharacterInfo *c = &CHARACTERS[cursor];

    draw_wallet(g);
    text_center("CHARACTERS", 40, 50, INK);

    for (int i = 0; i < CHARACTER_COUNT; i++) {
        int y = 130 + i * 70;
        Rectangle row = { (float)list_x, (float)y, (float)list_w, 56.0f };
        if (i == cursor) DrawRectangleRec(row, PLAYER);
        else DrawRectangleLinesEx(row, 2.0f, MUTED);
        if (i == cursor) DrawRectangle(list_x + 12, y + 12, 24, 32, RAYWHITE);  /* 和選取底色同色時才看得見 */
        DrawRectangle(list_x + 14, y + 14, 20, 28, CHARACTERS[i].color);
        Color text = i == cursor ? RAYWHITE : INK;
        DrawText(CHARACTERS[i].name, list_x + 46, y + 17, 22, text);
        /* 未解鎖蓋上暗色遮罩；狀態文字畫在遮罩上面才看得清楚 */
        float shade = lock_shade(g, i);
        if (shade > 0.0f) DrawRectangleRec(row, Fade(BLACK, 0.45f * shade));
        Color note = i == cursor || shade > 0.0f ? RAYWHITE : MUTED;
        if (shop_can_unlock(g, (CharacterId)i)) note = COIN;
        text_right(character_status(g, i), list_x + list_w - 14, y + 19, 18, note);
    }

    draw_preview(g, cursor, g->progress.accessory_selected, true, (Rectangle){ (float)info_x, 110.0f, (float)info_w, 190.0f });
    DrawText(c->skill, info_x, 318, 26, ACCENT);
    for (int n = 0; n < 3; n++) DrawText(c->lines[n], info_x, 356 + n * 26, 20, INK);
    if (cursor != CHARACTER_A) {
        DrawText(TextFormat("Charges as you run: fires by itself every %d m.", SKILL_ENERGY_METERS),
                 info_x, 440, 18, MUTED);
    }

    const char *action;
    if (cursor == (int)g->progress.character_selected) action = "In use";
    else if (g->progress.characters_unlocked & (1u << cursor)) action = "ENTER: use";
    else if (shop_can_unlock(g, (CharacterId)cursor)) action = "ENTER: unlock";
    else action = TextFormat("Run %d m in one go to unlock (best %d m)",
                             shop_unlock_meters((CharacterId)cursor), g->progress.high_score);
    text_center(TextFormat("UP / DOWN: browse     %s     ESC: back", action), 495, 18, INK);
}

static const char *accessory_action(const GameState *g, int id)
{
    if (id == g->progress.accessory_selected) return "ENTER: take off";
    if (shop_owns_accessory(g, (AccessoryId)id)) return "ENTER: wear";
    int price = shop_accessory_price((AccessoryId)id);
    if (g->progress.coins >= price) return TextFormat("ENTER: buy for %d coins", price);
    return TextFormat("Need %d more coins", price - g->progress.coins);
}

/* 造型商店：版面和角色畫面相同，左邊配件列表，右邊預覽目前選用的角色戴上配件 */
static void draw_shop(const GameState *g)
{
    const int list_x = 60, list_w = 330;
    const int info_x = 430, info_w = 470;
    int cursor = g->accessory_cursor;

    draw_wallet(g);
    text_center("SHOP", 40, 50, INK);

    for (int i = 0; i < ACCESSORY_COUNT; i++) {
        int y = 120 + i * 66;
        bool selected = i == cursor;
        Rectangle row = { (float)list_x, (float)y, (float)list_w, 54.0f };
        if (selected) DrawRectangleRec(row, PLAYER);
        else DrawRectangleLinesEx(row, 2.0f, MUTED);
        /* 色塊：白底上的一段頭帶 */
        DrawRectangle(list_x + 12, y + 13, 28, 28, RAYWHITE);
        DrawRectangle(list_x + 14, y + 22, 24, 10, ACCESSORIES[i].color);
        DrawText(ACCESSORIES[i].name, list_x + 52, y + 16, 22, selected ? RAYWHITE : INK);

        /* 還沒買的蓋上和角色畫面相同的暗色遮罩，買下時淡出；狀態文字畫在遮罩上面 */
        bool owned = shop_owns_accessory(g, (AccessoryId)i);
        float shade = owned ? g->buy_fade[i] / UNLOCK_FADE_SECONDS : 1.0f;
        if (shade > 0.0f) DrawRectangleRec(row, Fade(BLACK, 0.45f * shade));

        int right = list_x + list_w - 14;
        Color note = selected || shade > 0.0f ? RAYWHITE : MUTED;
        if (i == g->progress.accessory_selected) {
            text_right("Wearing", right, y + 18, 18, note);
        } else if (owned) {
            text_right("Owned", right, y + 18, 18, note);
        } else {
            /* 價格：買得起是金色（和角色的「Ready!」一樣），買不起是白色 */
            const char *price = TextFormat("%d", shop_accessory_price((AccessoryId)i));
            bool afford = g->progress.coins >= shop_accessory_price((AccessoryId)i);
            Color color = afford ? COIN : RAYWHITE;
            text_right(price, right, y + 17, 20, color);
            draw_coin((float)(right - MeasureText(price, 20) - 14), (float)y + 27.0f, 0.0f, 0.0f);
        }
    }

    draw_preview(g, g->progress.character_selected, cursor, false,
                 (Rectangle){ (float)info_x, 110.0f, (float)info_w, 190.0f });
    DrawText(ACCESSORIES[cursor].name, info_x, 318, 26, ACCENT);
    DrawText("A headband for every character.", info_x, 356, 20, INK);
    DrawText("Just for looks: it does not change the run.", info_x, 382, 20, INK);
    DrawText("Wear one at a time. Press ENTER again to take it off.", info_x, 420, 18, MUTED);

    text_center(TextFormat("UP / DOWN: browse     %s     ESC: back", accessory_action(g, cursor)), 495, 18, INK);
}

/* 按鍵外框，回傳右邊的 x，方便接著畫下一個 */
static int draw_key(const char *name, int x, int y)
{
    int w = MeasureText(name, 18) + 16;
    DrawRectangle(x, y, w, 28, RAYWHITE);
    DrawRectangleLinesEx((Rectangle){ (float)x, (float)y, (float)w, 28.0f }, 2.0f, INK);
    DrawText(name, x + 8, y + 5, 18, INK);
    return x + w + 8;
}

static void draw_help(void)
{
    static const char wall_key[] = { WALL_KEY, '\0' };
    static const struct {
        const char *keys[2];
        const char *action;
    } controls[] = {
        { { "SPACE", "UP" }, "Jump" },
        { { "DOWN", NULL },  "Duck, or drop fast in the air" },
        { { wall_key, NULL }, "Break a rock wall" },
        { { "P", "ESC" },    "Pause" },
        { { "F11", NULL },     "Fullscreen on / off" },
    };
    static const char *tips[] = {
        "The distance is your score.",
        "Coins buy headbands in the SHOP.",
        "",
        "Run far in a single run to",
        "unlock new characters. Their skill",
        "fires when the energy bar is full.",
        "",
        "Hidden spikes: coins in an arch",
        "mean jump, coins dipping down",
        "mean duck.",
        "",
        "Rock walls can't be jumped or",
        "ducked: press F to break them.",
    };
    const int left = 50, right = 560;

    text_center("HOW TO PLAY", 30, 50, INK);

    DrawText("CONTROLS", left, 110, 24, ACCENT);
    for (int i = 0; i < (int)(sizeof controls / sizeof controls[0]); i++) {
        int y = 150 + i * 56;
        int x = draw_key(controls[i].keys[0], left, y);
        if (controls[i].keys[1]) x = draw_key(controls[i].keys[1], x, y);
        DrawText(controls[i].action, left + 160, y + 5, 20, INK);
    }

    DrawText("TIPS", right, 110, 24, ACCENT);
    for (int i = 0; i < (int)(sizeof tips / sizeof tips[0]); i++) {
        DrawText(tips[i], right, 150 + i * 24, 18, INK);
    }

    text_center("ESC or ENTER: back", 495, 18, INK);
}

static void draw_overlay(const char *title, const char *detail, const char *note, const char *hint)
{
    DrawRectangle(0, 130, LOGIC_WIDTH, 200, Fade(RAYWHITE, 0.9f));
    text_center(title, 150, 60, INK);
    text_center(detail, 222, 24, ACCENT);
    if (note) text_center(note, 256, 20, PLANT);
    if (hint) text_center(hint, 292, 20, INK);
}

/* 結束畫面：本局剛達到門檻、可以去解鎖的角色 */
static const char *unlock_note(const GameState *g)
{
    static char text[128];
    if (!g->new_unlocks) return NULL;

    /* 不用 TextFormat：它只有幾個輪流使用的暫存區，和同一行的其他文字一起用會被覆蓋 */
    int length = snprintf(text, sizeof text, "Unlock in CHARACTERS:");
    bool first = true;
    for (int id = 0; id < CHARACTER_COUNT; id++) {
        if (!(g->new_unlocks & (1u << id))) continue;
        length += snprintf(text + length, sizeof text - (size_t)length, "%s %s", first ? "" : " and", CHARACTERS[id].name);
        first = false;
    }
    snprintf(text + length, sizeof text - (size_t)length, "!");
    return text;
}

void render_draw(const GameState *g)
{
    /* 以邏輯座標繪製，再由鏡頭放大到視窗大小 */
    Camera2D camera = { .zoom = (float)RENDER_SCALE };

    BeginTextureMode(canvas);
    ClearBackground(SKY);
    BeginMode2D(camera);

    switch (g->phase) {
    case PHASE_MENU:      draw_menu(g); break;
    case PHASE_CHARACTER: draw_characters(g); break;
    case PHASE_SHOP:      draw_shop(g); break;
    case PHASE_HELP:      draw_help(); break;
    case PHASE_PLAYING:
        draw_world(g);
        draw_hud(g);
        break;
    case PHASE_PAUSED:
        draw_world(g);
        draw_hud(g);
        draw_overlay("PAUSED", TextFormat("%d m", g->score), NULL, "P or ENTER: resume     ESC: main menu");
        break;
    case PHASE_GAME_OVER:
        draw_world(g);
        draw_hud(g);
        draw_overlay("GAME OVER",
                     TextFormat(g->new_record ? "New best: %d m   Coins: +%d" : "%d m   Coins: +%d",
                                g->score, g->run_coins),
                     unlock_note(g),
                     /* 按鍵生效後才顯示，避免看到提示卻按了沒反應 */
                     g->phase_time >= RESTART_DELAY ? "SPACE or ENTER: retry     ESC: main menu" : NULL);
        break;
    }

    EndMode2D();
    EndTextureMode();

    /* 畫布貼到視窗。RenderTexture 上下顛倒，來源高度用負值翻回來。
     * 半透明的圖形會讓畫布的透明度變低，照一般方式貼到黑底上會變暗，
     * 所以不做混色，直接把顏色整張複製過去。 */
    BeginDrawing();
    ClearBackground(BLACK);
    Rectangle source = { 0.0f, 0.0f, (float)RENDER_WIDTH, -(float)RENDER_HEIGHT };
    rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
    DrawTexturePro(canvas.texture, source, canvas_in_window(), (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
    EndBlendMode();
    EndDrawing();
}

void render_shutdown(void)
{
    UnloadRenderTexture(canvas);
    CloseWindow();
}
