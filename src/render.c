/* 方塊版畫面。M4 會換成圖片，並改為 1920×1080 繪製。 */
#include "render.h"

#include "raylib.h"

static const Color SKY       = { 240, 244, 248, 255 };
static const Color INK       = {  45,  55,  72, 255 };
static const Color MUTED     = { 113, 128, 150, 255 };
static const Color ACCENT    = { 221, 107,  32, 255 };
static const Color GROUND    = { 203, 213, 224, 255 };
static const Color PLAYER    = {  49, 130, 206, 255 };
static const Color PLANT     = {  47, 133,  90, 255 };
static const Color FLYER     = { 197,  48,  48, 255 };
static const Color EITHER    = { 128,  90, 213, 255 };   /* 可蹲可跳 */
static const Color COIN      = { 236, 181,  32, 255 };
static const Color COIN_EDGE = { 183, 121,  31, 255 };

bool render_init(void)
{
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Runner");
    if (!IsWindowReady()) return false;
    SetTargetFPS(60);
    return true;
}

static void text_center(const char *text, int y, int size, Color color)
{
    DrawText(text, (LOGIC_WIDTH - MeasureText(text, size)) / 2, y, size, color);
}

static void text_right(const char *text, int right, int y, int size, Color color)
{
    DrawText(text, right - MeasureText(text, size), y, size, color);
}

static void draw_coin(float x, float y)
{
    DrawCircleV((Vector2){ x, y }, COIN_RADIUS, COIN_EDGE);
    DrawCircleV((Vector2){ x, y }, COIN_RADIUS - 3.0f, COIN);
}

static void draw_wallet(const GameState *g)
{
    draw_coin(34, 34);
    DrawText(TextFormat("%d", g->progress.coins), 52, 24, 20, INK);
}

/* 一排尖刺。tip_y 是尖端，base_y 是底部，尖端可朝上或朝下。 */
static void draw_teeth(float x, float w, int count, float tip_y, float base_y, Color color)
{
    float tooth = w / (float)count;
    for (int n = 0; n < count; n++) {
        Vector2 left  = { x + tooth * (float)n, base_y };
        Vector2 right = { left.x + tooth, base_y };
        Vector2 tip   = { left.x + tooth / 2.0f, tip_y };
        /* raylib 的三角形頂點要逆時針 */
        if (tip_y < base_y) DrawTriangle(tip, left, right, color);
        else DrawTriangle(tip, right, left, color);
    }
}

static void draw_trap(const Obstacle *o)
{
    const float teeth = 40.0f;
    if (o->hidden >= 1.0f) return;

    Box b = game_obstacle_box(o);
    if (o->type == OBSTACLE_TRAP_BELOW) {
        draw_teeth(b.x, b.w, 3, b.y, b.y + b.h, FLYER);
    } else {
        float base = b.y + b.h - teeth;
        if (base > 0.0f) DrawRectangleRec((Rectangle){ b.x, 0.0f, b.w, base }, ACCENT);
        draw_teeth(b.x, b.w, 3, b.y + b.h, base, ACCENT);
    }
}

static void draw_world(const GameState *g)
{
    const Color colors[] = {
        [OBSTACLE_SMALL]   = PLANT,
        [OBSTACLE_LARGE]   = PLANT,
        [OBSTACLE_FLYING]  = FLYER,
        [OBSTACLE_HANGING] = ACCENT,
        [OBSTACLE_SPIKE]   = FLYER,
        [OBSTACLE_BAR]     = EITHER,
    };

    DrawRectangle(0, (int)GROUND_Y, LOGIC_WIDTH, LOGIC_HEIGHT - (int)GROUND_Y, GROUND);
    DrawRectangle(0, (int)GROUND_Y, LOGIC_WIDTH, 3, MUTED);

    /* 地面刻痕，讓玩家感覺得到速度 */
    int shift = (int)g->distance % 80;
    for (int x = -shift; x < LOGIC_WIDTH; x += 80) {
        DrawRectangle(x, (int)GROUND_Y + 20, 30, 4, MUTED);
        DrawRectangle(x + 45, (int)GROUND_Y + 48, 16, 4, MUTED);
    }

    for (int i = 0; i < MAX_ROADS; i++) {
        const Road *r = &g->roads[i];
        if (!r->active) continue;
        DrawRectangleRec((Rectangle){ r->x, r->y, r->w, ROAD_THICKNESS }, GROUND);
        DrawRectangleRec((Rectangle){ r->x, r->y, r->w, 3.0f }, MUTED);
    }

    for (int i = 0; i < MAX_COINS; i++) {
        if (g->coins[i].active) draw_coin(g->coins[i].x, g->coins[i].y);
    }

    for (int i = 0; i < MAX_OBSTACLES; i++) {
        const Obstacle *o = &g->obstacles[i];
        if (!o->active) continue;
        if (o->type == OBSTACLE_TRAP_BELOW || o->type == OBSTACLE_TRAP_ABOVE) {
            draw_trap(o);
            continue;
        }
        if (o->type == OBSTACLE_SPIKE) {
            draw_teeth(o->x, o->w, 2, o->y, o->y + o->h, FLYER);
            continue;
        }
        bool  mid = o->type == OBSTACLE_FLYING && o->floor_y - (o->y + o->h) >= FLYING_MID;
        Color color = mid ? EITHER : colors[o->type];
        float w = o->w / (float)o->count;
        for (int n = 0; n < o->count; n++) {
            Rectangle r = { o->x + w * (float)n + 1.0f, o->y, w - 2.0f, o->h };
            DrawRectangleRec(r, color);
        }
    }

    Box p = game_player_box(g);
    DrawRectangleRec((Rectangle){ p.x, p.y, p.w, p.h }, PLAYER);
    DrawRectangleRec((Rectangle){ p.x + p.w - 14.0f, p.y + 8.0f, 6.0f, 6.0f }, RAYWHITE);
}

static void draw_hud(const GameState *g)
{
    draw_wallet(g);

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

typedef struct {
    const char *name, *note;
} ListRow;

static void draw_list(const GameState *g, const char *title, const ListRow *rows, int count)
{
    draw_wallet(g);
    text_center(title, 60, 50, INK);
    for (int i = 0; i < count; i++) {
        int y = 170 + i * 60;
        Rectangle frame = { LOGIC_WIDTH / 2.0f - 240.0f, (float)y - 12.0f, 480.0f, 48.0f };
        DrawRectangleLinesEx(frame, 2.0f, MUTED);
        DrawText(rows[i].name, LOGIC_WIDTH / 2 - 220, y, 24, INK);
        text_right(rows[i].note, LOGIC_WIDTH / 2 + 220, y, 24, MUTED);
    }
    text_center("Coming soon", 390, 24, ACCENT);     /* TODO(M2) */
    text_center("ESC: back", 480, 20, INK);
}

static void draw_characters(const GameState *g)
{
    ListRow rows[CHARACTER_COUNT] = {
        [CHARACTER_A] = { "Character A", "Selected" },
        [CHARACTER_B] = { "Character B", TextFormat("%d coins", PRICE_CHARACTER_B) },
        [CHARACTER_C] = { "Character C", TextFormat("%d coins", PRICE_CHARACTER_C) },
    };
    draw_list(g, "CHARACTERS", rows, CHARACTER_COUNT);
}

static void draw_shop(const GameState *g)
{
    ListRow rows[] = {
        { "Magnet", TextFormat("%d coins", PRICE_MAGNET) },
        { "Shield", TextFormat("%d coins", PRICE_SHIELD) },
    };
    draw_list(g, "SHOP", rows, 2);
}

static void draw_overlay(const char *title, const char *detail, const char *hint)
{
    DrawRectangle(0, 130, LOGIC_WIDTH, 200, Fade(RAYWHITE, 0.9f));
    text_center(title, 150, 60, INK);
    text_center(detail, 225, 24, ACCENT);
    if (hint) text_center(hint, 285, 20, INK);
}

void render_draw(const GameState *g)
{
    /* 以邏輯座標繪製，再由鏡頭放大到視窗大小 */
    Camera2D camera = { .zoom = (float)GetScreenWidth() / LOGIC_WIDTH };

    BeginDrawing();
    ClearBackground(SKY);
    BeginMode2D(camera);

    switch (g->phase) {
    case PHASE_MENU:      draw_menu(g); break;
    case PHASE_CHARACTER: draw_characters(g); break;
    case PHASE_SHOP:      draw_shop(g); break;
    case PHASE_PLAYING:
        draw_world(g);
        draw_hud(g);
        break;
    case PHASE_PAUSED:
        draw_world(g);
        draw_hud(g);
        draw_overlay("PAUSED", TextFormat("%d m", g->score), "P or ENTER: resume     ESC: main menu");
        break;
    case PHASE_GAME_OVER:
        draw_world(g);
        draw_hud(g);
        draw_overlay("GAME OVER",
                     TextFormat(g->new_record ? "New best: %d m   Coins: +%d" : "%d m   Coins: +%d",
                                g->score, g->run_coins),
                     /* 按鍵生效後才顯示，避免看到提示卻按了沒反應 */
                     g->phase_time >= RESTART_DELAY ? "SPACE or ENTER: retry     ESC: main menu" : NULL);
        break;
    }

    EndMode2D();
    EndDrawing();
}

void render_shutdown(void)
{
    CloseWindow();
}
