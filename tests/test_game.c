/* 邏輯測試，不開視窗，也不連結 raylib。 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "game.h"
#include "save.h"
#include "settings.h"
#include "shop.h"

static int checks, failures;

#define CHECK(cond)                                                     \
    do {                                                                \
        checks++;                                                       \
        if (!(cond)) {                                                  \
            failures++;                                                 \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
        }                                                               \
    } while (0)

static const GameInput NONE    = {0};
static const GameInput JUMP    = { .jump_pressed = true };
static const GameInput DUCK    = { .duck_held = true };
static const GameInput PAUSE   = { .pause_pressed = true };
static const GameInput BACK    = { .back_pressed = true };
static const GameInput UP      = { .menu_up_pressed = true };
static const GameInput DOWN    = { .menu_down_pressed = true };
static const GameInput CONFIRM = { .confirm_pressed = true };

static void step(GameState *g, GameInput in) { game_update(g, &in, TICK); }

static void steps(GameState *g, GameInput in, int n)
{
    while (n-- > 0) step(g, in);
}

static GameState new_run(uint32_t seed)
{
    GameState g;
    game_init(&g, seed);
    step(&g, CONFIRM);
    return g;
}

static void clear_world(GameState *g)
{
    memset(g->obstacles, 0, sizeof g->obstacles);
    memset(g->roads, 0, sizeof g->roads);
    memset(g->coins, 0, sizeof g->coins);
    g->spawn_distance = 1e9f;
}

static void put_obstacle(GameState *g, float x, float y, float w, float h)
{
    clear_world(g);
    g->obstacles[0] = (Obstacle){ .active = true, .count = 1, .x = x, .y = y, .w = w, .h = h };
}

static void kill_player(GameState *g)
{
    put_obstacle(g, PLAYER_X + 10, GROUND_Y - SMALL_H, SMALL_W, SMALL_H);
    step(g, NONE);
}

static void test_init(void)
{
    GameState g;
    game_init(&g, 0);
    CHECK(g.phase == PHASE_MENU);
    CHECK(g.menu_cursor == MENU_START);
    CHECK(g.progress.coins == 0 && g.progress.high_score == 0);
    CHECK(g.progress.characters_unlocked & (1u << g.progress.character_selected));
    CHECK(g.progress.accessories_unlocked == 0 && g.progress.accessory_selected == ACCESSORY_NONE);
    CHECK(g.rng != 0);
}

/* 開新的一局時，道具、磁鐵、護盾、能量、技能都歸零 */
static void test_new_run_resets_items(void)
{
    GameState g = new_run(1);
    kill_player(&g);
    CHECK(g.phase == PHASE_GAME_OVER);
    g.items[0] = (Item){ .active = true, .type = ITEM_SHIELD, .x = 500.0f, .y = 400.0f };
    g.magnet_time = 3.0f;
    g.shield_ready = true;
    g.shield_time = 0.5f;
    g.skill_energy = 1.0f;
    g.skill_time = 2.0f;
    g.next_item_distance = 1.0f;
    while (g.phase_time < RESTART_DELAY) step(&g, NONE);
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_PLAYING);
    for (int i = 0; i < MAX_ITEMS; i++) CHECK(!g.items[i].active);
    CHECK(g.magnet_time == 0.0f && !g.shield_ready && g.shield_time == 0.0f &&
          g.skill_energy == 0.0f && g.skill_time == 0.0f);
    CHECK(g.next_item_distance == ITEM_INTERVAL_METERS * PX_PER_METER);
}

static void test_take_events_clears(void)
{
    GameState g;
    game_init(&g, 1);
    g.events = EVENT_JUMP | EVENT_COIN;
    CHECK(game_take_events(&g) == (EVENT_JUMP | EVENT_COIN));
    CHECK(game_take_events(&g) == 0);
}

static void test_menu(void)
{
    GameState g;
    game_init(&g, 1);

    step(&g, UP);
    CHECK(g.menu_cursor == MENU_QUIT);          /* 上下循環 */
    step(&g, DOWN);
    CHECK(g.menu_cursor == MENU_START);

    step(&g, DOWN);
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_CHARACTER);
    step(&g, BACK);
    CHECK(g.phase == PHASE_MENU);

    step(&g, DOWN);
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_SHOP);
    step(&g, BACK);
    CHECK(g.phase == PHASE_MENU && g.menu_cursor == MENU_SHOP);

    step(&g, DOWN);
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_HELP);
    step(&g, BACK);
    CHECK(g.phase == PHASE_MENU);
    step(&g, CONFIRM);                          /* Enter 也能返回 */
    CHECK(g.phase == PHASE_HELP);
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_MENU && g.menu_cursor == MENU_HELP);

    step(&g, BACK);                             /* 主畫面按 ESC 不會離開 */
    CHECK(g.phase == PHASE_MENU && !g.quit_requested);

    step(&g, DOWN);
    step(&g, CONFIRM);
    CHECK(g.quit_requested);
}

static void test_character_screen(void)
{
    GameState g;
    game_init(&g, 1);
    step(&g, DOWN);
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_CHARACTER);
    CHECK(g.character_cursor == (int)g.progress.character_selected);

    step(&g, DOWN);
    CHECK(g.character_cursor == CHARACTER_B);
    step(&g, UP);
    step(&g, UP);
    CHECK(g.character_cursor == CHARACTER_C);   /* 上下循環 */
    step(&g, (GameInput){ .jump_pressed = true, .menu_up_pressed = true });   /* ↑ 鍵 */
    CHECK(g.character_cursor == CHARACTER_B && g.phase == PHASE_CHARACTER);
    step(&g, BACK);
    CHECK(g.phase == PHASE_MENU && g.menu_cursor == MENU_CHARACTER);
}

static void test_start_key_does_not_jump(void)
{
    GameState g;
    game_init(&g, 1);
    step(&g, (GameInput){ .confirm_pressed = true, .jump_pressed = true });   /* 空白鍵 */
    step(&g, NONE);
    CHECK(g.phase == PHASE_PLAYING);
    CHECK(g.player.on_ground);
}

static void test_jump(void)
{
    GameState g = new_run(1);
    clear_world(&g);

    step(&g, JUMP);
    CHECK(!g.player.on_ground);
    CHECK(game_take_events(&g) & EVENT_JUMP);

    float top = g.player.y;
    int ticks = 1;
    while (!g.player.on_ground && ticks < 600) {
        step(&g, JUMP);                         /* 空中一直按也不能再跳 */
        if (!g.player.on_ground) CHECK(!(g.events & EVENT_JUMP));
        top = fminf(top, g.player.y);
        ticks++;
    }
    CHECK(g.player.y == GROUND_Y);
    CHECK(game_take_events(&g) & EVENT_LAND);
    CHECK(fabsf((GROUND_Y - top) - 144.6f) < 2.0f);
    CHECK(fabsf((float)ticks * TICK - 0.643f) < 0.03f);
}

/* 起跳、落地動畫用的計時 */
static void test_jump_animation_timers(void)
{
    GameState g;
    game_init(&g, 1);
    CHECK(g.player.jump_time == PLAYER_ANIM_IDLE);  /* 開局不播動畫 */
    CHECK(g.player.land_time == PLAYER_ANIM_IDLE);

    g = new_run(1);
    clear_world(&g);
    CHECK(g.player.jump_time == PLAYER_ANIM_IDLE);
    CHECK(g.player.land_time == PLAYER_ANIM_IDLE);
    steps(&g, NONE, 3);
    CHECK(g.player.jump_time == PLAYER_ANIM_IDLE);  /* 最多累積到 PLAYER_ANIM_IDLE */

    step(&g, JUMP);
    CHECK(g.player.jump_time == 0.0f);
    CHECK(g.player.jump_y == GROUND_Y);
    step(&g, NONE);
    CHECK(fabsf(g.player.jump_time - TICK) < 1e-6f);

    while (!g.player.on_ground) step(&g, NONE);
    CHECK(g.player.land_time == 0.0f);
    CHECK(g.player.land_y == GROUND_Y);
    CHECK(fabsf(g.player.land_speed - JUMP_SPEED) < 60.0f);  /* 落回原高度，速度和起跳時差不多 */
    float normal = g.player.land_speed;

    step(&g, JUMP);                             /* 按住蹲往下衝，落地更快 */
    steps(&g, NONE, 10);
    while (!g.player.on_ground) step(&g, DUCK);
    CHECK(g.player.land_speed > normal);

    steps(&g, NONE, 2);                         /* 暫停時不計時 */
    float t = g.player.land_time;
    step(&g, PAUSE);
    steps(&g, NONE, 30);
    CHECK(g.player.land_time == t);
}

static void test_fast_fall(void)
{
    GameState g = new_run(1);
    clear_world(&g);
    step(&g, JUMP);
    int ticks = 0;
    while (!g.player.on_ground && ticks < 600) {
        step(&g, DUCK);
        ticks++;
    }
    CHECK(ticks < 10);
    CHECK(g.player.ducking);                    /* 落地後接著蹲下 */
    step(&g, NONE);
    CHECK(!g.player.ducking);
}

static void test_collision_edges(void)
{
    float right = PLAYER_X + PLAYER_STAND_W - HITBOX_INSET;     /* 碰撞框右緣 */
    float dx = (SPEED_START + SPEED_GAIN) * TICK;               /* 略大於一步的位移 */

    GameState g = new_run(1);
    put_obstacle(&g, right + dx, GROUND_Y - SMALL_H, SMALL_W, SMALL_H);
    step(&g, NONE);
    CHECK(g.phase == PHASE_PLAYING);            /* 剛好還沒碰到 */
    step(&g, NONE);
    CHECK(g.phase == PHASE_GAME_OVER);          /* 重疊 */
    CHECK(game_take_events(&g) & EVENT_DEATH);

    g = new_run(1);
    put_obstacle(&g, PLAYER_X, GROUND_Y - PLAYER_STAND_H - FLYING_H, FLYING_W, FLYING_H);
    step(&g, NONE);
    CHECK(g.phase == PHASE_PLAYING);            /* 上下相鄰 */
}

static bool survives_flyer(float height, GameInput in)
{
    GameState g = new_run(1);
    put_obstacle(&g, PLAYER_X + 100, GROUND_Y - height - FLYING_H, FLYING_W, FLYING_H);
    steps(&g, in, 60);
    return g.phase == PHASE_PLAYING;
}

static void test_flyer_heights(void)
{
    CHECK(!survives_flyer(FLYING_LOW, NONE));
    CHECK(!survives_flyer(FLYING_LOW, DUCK));
    CHECK(!survives_flyer(FLYING_MID, NONE));
    CHECK(survives_flyer(FLYING_MID, DUCK));
}

static bool inside_road(const GameState *g)
{
    Box p = game_player_box(g);
    for (int i = 0; i < MAX_ROADS; i++) {
        const Road *r = &g->roads[i];
        /* 蹲下時較寬，但高度碰不到道路；浮點誤差留 0.01 px */
        if (r->active && p.x < r->x + r->w && r->x < p.x + PLAYER_STAND_W &&
            p.y + 0.01f < r->y + ROAD_THICKNESS && r->y + 0.01f < p.y + p.h) return true;
    }
    return false;
}

static void test_road(void)
{
    float top = GROUND_Y - ROAD_HEIGHT;
    CHECK(ROAD_HEIGHT < JUMP_SPEED * JUMP_SPEED / (2.0f * GRAVITY));    /* 跳得上去 */

    GameState g = new_run(1);
    clear_world(&g);
    g.roads[0] = (Road){ true, 0.0f, top, 900.0f };
    steps(&g, NONE, 5);
    CHECK(g.player.y == GROUND_Y);              /* 不跳就留在下層 */

    bool passed = false;
    for (int i = 0; i < 120; i++) {
        step(&g, JUMP);                         /* 在下層一直跳也上不去 */
        if (inside_road(&g) || g.player.y <= top) passed = true;
    }
    CHECK(!passed);

    g = new_run(1);                             /* 從入口跳上去 */
    clear_world(&g);
    g.roads[0] = (Road){ true, PLAYER_X + PLAYER_STAND_W + 90.0f, top, 900.0f };
    step(&g, JUMP);
    steps(&g, NONE, 40);
    CHECK(g.player.on_ground && g.player.y == top);
    step(&g, DUCK);
    CHECK(g.player.ducking && g.player.y == top);
    step(&g, JUMP);
    CHECK(!g.player.on_ground && g.player.y < top);     /* 上層也能跳 */
    steps(&g, NONE, 45);
    CHECK(g.player.on_ground && g.player.y == top);

    int ticks = 0;
    while (g.player.on_ground && ticks++ < 600) step(&g, NONE);
    CHECK(g.roads[0].x + g.roads[0].w <= PLAYER_X);     /* 到盡頭才落下 */
    steps(&g, NONE, 30);
    CHECK(g.player.on_ground && g.player.y == GROUND_Y);

    g = new_run(1);                             /* 吊掛障礙：站著會撞，蹲下能過 */
    put_obstacle(&g, PLAYER_X + 100, top + ROAD_THICKNESS, HANGING_W,
                 ROAD_HEIGHT - ROAD_THICKNESS - FLYING_MID);
    GameState standing = g;
    steps(&standing, NONE, 60);
    CHECK(standing.phase == PHASE_GAME_OVER);
    steps(&g, DUCK, 60);
    CHECK(g.phase == PHASE_PLAYING);
}

/* 以各種速度和時機在入口起跳：一定會乾淨地進入上層或下層 */
static void test_road_entry_timing(void)
{
    int upper = 0, lower = 0, inside = 0;
    for (float speed = SPEED_START; speed <= SPEED_MAX; speed += 60.0f) {
        for (float lead = -20.0f; lead < speed * 0.8f; lead += 3.0f) {
            GameState g = new_run(1);
            clear_world(&g);
            g.speed = speed;
            g.roads[0] = (Road){ true, PLAYER_X + PLAYER_STAND_W + lead, GROUND_Y - ROAD_HEIGHT, 5000.0f };
            step(&g, JUMP);
            for (int i = 0; i < 90; i++) {
                if (inside_road(&g)) inside++;
                step(&g, NONE);
            }
            CHECK(g.player.on_ground);
            if (g.player.y == GROUND_Y) lower++;
            else upper++;
        }
    }
    CHECK(inside == 0);
    CHECK(upper > 0 && lower > 0);
}

/* 在障礙前各種距離起跳，回傳能通過的時間範圍（秒） */
static float jump_window(const Obstacle *o, bool under_road, float speed)
{
    int ok = 0;
    for (float lead = -10.0f; lead < speed; lead += 1.0f) {
        GameState g = new_run(1);
        clear_world(&g);
        g.speed = speed;
        if (under_road) g.roads[0] = (Road){ true, 0.0f, GROUND_Y - ROAD_HEIGHT, 5000.0f };
        g.obstacles[0] = *o;
        g.obstacles[0].x = PLAYER_X + PLAYER_STAND_W + lead;
        step(&g, JUMP);
        while (g.phase == PHASE_PLAYING && g.obstacles[0].active) step(&g, NONE);
        if (g.phase == PHASE_PLAYING) ok++;
    }
    return (float)ok / speed;
}

static bool survives(const Obstacle *o, GameInput in)
{
    GameState g = new_run(1);
    clear_world(&g);
    g.obstacles[0] = *o;
    g.obstacles[0].x = PLAYER_X + 100.0f;
    steps(&g, in, 60);
    return g.phase == PHASE_PLAYING;
}

static void test_actions(void)
{
    Obstacle pillar = { .active = true, .type = OBSTACLE_HANGING, .count = 1,
                        .y = 0.0f, .w = HANGING_W, .h = GROUND_Y - FLYING_MID };
    Obstacle spike  = { .active = true, .type = OBSTACLE_SPIKE, .count = 1,
                        .y = GROUND_Y - SPIKE_H, .w = SPIKE_W, .h = SPIKE_H };
    CHECK(survives(&pillar, DUCK) && !survives(&pillar, NONE));
    CHECK(!survives(&spike, DUCK) && !survives(&spike, NONE));

    Obstacle flyer = { .active = true, .type = OBSTACLE_FLYING, .count = 1,
                       .y = GROUND_Y - FLYING_MID - FLYING_H, .w = FLYING_W, .h = FLYING_H };
    Obstacle bar   = { .active = true, .type = OBSTACLE_BAR, .count = 1,
                       .y = GROUND_Y - BAR_BOTTOM - BAR_H, .w = BAR_W, .h = BAR_H };
    CHECK(survives(&flyer, DUCK) && !survives(&flyer, NONE));
    CHECK(survives(&bar, DUCK) && !survives(&bar, NONE));

    float tightest = 1e9f, tightest_bar = 1e9f;
    for (float speed = SPEED_START; speed <= SPEED_MAX; speed += 60.0f) {
        /* 落地後會站著撞上，所以任何時機起跳都不能通過 */
        CHECK(jump_window(&pillar, false, speed) == 0.0f);
        tightest = fminf(tightest, jump_window(&spike, true, speed));
        CHECK(jump_window(&flyer, false, speed) > 0.1f);
        tightest_bar = fminf(tightest_bar, jump_window(&bar, true, speed));
    }
    CHECK(tightest > 0.08f);
    CHECK(tightest_bar > 0.04f);                /* 跳較難，但也可以蹲 */
    printf("jump window: spike at least %.2f s, bar at least %.2f s\n", tightest, tightest_bar);
}

static bool is_trap(const Obstacle *o)
{
    return o->type == OBSTACLE_TRAP_BELOW || o->type == OBSTACLE_TRAP_ABOVE;
}

/* 陷阱：各種速度下都先藏著，並在必須起跳之前完全刺出 */
static void test_traps(void)
{
    Obstacle below = { .active = true, .type = OBSTACLE_TRAP_BELOW, .count = 1, .hidden = 1.0f,
                       .y = GROUND_Y - TRAP_H, .w = TRAP_W, .h = TRAP_H };
    Obstacle above = { .active = true, .type = OBSTACLE_TRAP_ABOVE, .count = 1, .hidden = 1.0f,
                       .y = 0.0f, .w = TRAP_W, .h = GROUND_Y - FLYING_MID };

    Obstacle below_out = below, above_out = above;      /* 已完全刺出，玩家遇到時的樣子 */
    below_out.hidden = above_out.hidden = 0.0f;

    for (float speed = SPEED_START; speed <= SPEED_MAX; speed += 60.0f) {
        GameState g = new_run(1);
        clear_world(&g);
        g.speed = speed;
        g.obstacles[0] = below;
        g.obstacles[0].x = PLAYER_X + PLAYER_STAND_W + speed * 1.0f;
        float shown_at = 0.0f, done_at = 0.0f;
        while (g.phase == PHASE_PLAYING) {
            step(&g, NONE);
            float seconds = (g.obstacles[0].x - (PLAYER_X + PLAYER_STAND_W)) / g.speed;
            if (shown_at == 0.0f && g.obstacles[0].hidden < 1.0f) shown_at = seconds;
            if (done_at == 0.0f && g.obstacles[0].hidden == 0.0f) done_at = seconds;
        }
        CHECK(shown_at > 0.5f && shown_at <= TRAP_REVEAL_SECONDS);
        CHECK(done_at > JUMP_SPEED / GRAVITY + 0.05f);
        CHECK(jump_window(&below_out, false, speed) > 0.1f);
        CHECK(jump_window(&above_out, false, speed) == 0.0f);
    }

    GameState g = new_run(1);                   /* 藏著的時候碰不到 */
    clear_world(&g);
    g.obstacles[0] = below;
    g.obstacles[0].x = PLAYER_X;
    CHECK(game_obstacle_box(&g.obstacles[0]).h == 0.0f);

    g.obstacles[0] = above;                     /* 從上方刺出的要蹲 */
    g.obstacles[0].x = PLAYER_X + 400.0f;
    GameState standing = g;
    steps(&g, DUCK, 90);
    steps(&standing, NONE, 90);
    CHECK(g.phase == PHASE_PLAYING && standing.phase == PHASE_GAME_OVER);
}

static const GameInput BREAK = { .wall_pressed = true };

static Obstacle make_wall(float x)
{
    return (Obstacle){ .active = true, .type = OBSTACLE_WALL, .count = 1, .x = x, .y = 0.0f,
                       .w = WALL_W, .h = GROUND_Y, .floor_y = GROUND_Y };
}

/* 牆壁：跳、蹲都過不去；出現在畫面上之後按鍵就能破牆，之前按沒用 */
static void test_wall(void)
{
    for (float speed = SPEED_START; speed <= SPEED_MAX; speed += 60.0f) {
        GameState g = new_run(1);
        clear_world(&g);
        g.speed = speed;
        g.obstacles[0] = make_wall(LOGIC_WIDTH + 30.0f);
        float window = 0.0f;
        while (g.phase == PHASE_PLAYING) {
            step(&g, NONE);
            if (game_wall_armed(&g, &g.obstacles[0])) window += TICK;
        }
        float on_screen = (LOGIC_WIDTH - (PLAYER_X + PLAYER_STAND_W)) / speed;
        CHECK(window > 0.7f && window > on_screen - 0.05f);    /* 一出現就能按，最高速約 0.72 秒 */
    }

    static const GameInput actions[] = { { .jump_pressed = true }, { .duck_held = true } };
    for (int i = 0; i < 2; i++) {
        GameState g = new_run(1);
        clear_world(&g);
        g.obstacles[0] = make_wall(PLAYER_X + 300.0f);
        for (int n = 0; n < 120 && g.phase == PHASE_PLAYING; n++) step(&g, actions[i]);
        CHECK(g.phase == PHASE_GAME_OVER);
    }

    GameState g = new_run(1);
    clear_world(&g);
    g.obstacles[0] = make_wall(LOGIC_WIDTH + 100.0f);
    while (g.obstacles[0].x > LOGIC_WIDTH + 2.0f * g.speed * TICK) {
        step(&g, BREAK);                        /* 還沒出現在畫面上 */
        CHECK(g.obstacles[0].active && !game_wall_armed(&g, &g.obstacles[0]));
    }
    while (!game_wall_armed(&g, &g.obstacles[0])) step(&g, NONE);
    game_take_events(&g);
    step(&g, BREAK);                            /* 一出現就按 */
    CHECK(!g.obstacles[0].active && (game_take_events(&g) & EVENT_WALL_BREAK));
    steps(&g, NONE, 120);
    CHECK(g.phase == PHASE_PLAYING);

    /* 兩面牆時，按一次只打破最近的那一面 */
    g = new_run(1);
    clear_world(&g);
    g.obstacles[0] = make_wall(PLAYER_X + 200.0f);
    g.obstacles[1] = make_wall(PLAYER_X + 260.0f);
    step(&g, BREAK);
    CHECK(!g.obstacles[0].active && g.obstacles[1].active);
    step(&g, BREAK);
    CHECK(!g.obstacles[1].active);
}

/* 空隙型：一直蹲著能過但吃不到金幣；在空隙站起來能吃到，也來得及再蹲下 */
static void test_duck_run_gap(void)
{
    for (float speed = SPEED_START; speed <= SPEED_MAX; speed += 60.0f) {
        float gap = PLAYER_STAND_W + speed * DUCK_RUN_STAND_SECONDS;
        GameState start = new_run(1);
        put_obstacle(&start, PLAYER_X + 300.0f, 0.0f, HANGING_W, GROUND_Y - FLYING_MID);
        start.speed = speed;
        start.obstacles[1] = start.obstacles[0];
        start.obstacles[1].x += HANGING_W + gap;
        float middle = start.obstacles[1].x - gap / 2.0f;
        start.coins[0] = (Coin){ .active = true, .x = middle - STAND_COIN_SPACING / 2.0f, .y = GROUND_Y - STAND_COIN_HEIGHT };
        start.coins[1] = (Coin){ .active = true, .x = middle + STAND_COIN_SPACING / 2.0f, .y = GROUND_Y - STAND_COIN_HEIGHT };

        GameState g = start;
        while (g.phase == PHASE_PLAYING && g.obstacles[1].active) step(&g, DUCK);
        CHECK(g.phase == PHASE_PLAYING && g.run_coins == 0);

        g = start;                              /* 前後各留 0.1 秒，比較像真人 */
        while (g.phase == PHASE_PLAYING && g.obstacles[1].active) {
            float margin = 0.1f * g.speed;
            bool clear = g.obstacles[0].x + HANGING_W + margin < PLAYER_X &&
                         g.obstacles[1].x - margin > PLAYER_X + PLAYER_STAND_W;
            step(&g, clear ? NONE : DUCK);
        }
        CHECK(g.phase == PHASE_PLAYING && g.run_coins == 2);
    }
}

/* 洞：不跳會乾淨地掉到下層，跳過去會留在上層，下層也能從洞跳上來 */
static void test_road_holes(void)
{
    float top = GROUND_Y - ROAD_HEIGHT;
    for (float speed = SPEED_START; speed <= SPEED_MAX; speed += 60.0f) {
        float hole = PLAYER_STAND_W + speed * ROAD_HOLE_SECONDS;
        GameState start = new_run(1);
        clear_world(&start);
        start.speed = speed;
        start.player.y = top;
        start.roads[0] = (Road){ true, 0.0f, top, PLAYER_X + 20.0f };
        start.roads[1] = (Road){ true, PLAYER_X + 20.0f + hole, top, 5000.0f };

        GameState g = start;
        float last_y = g.player.y;
        for (int i = 0; i < 60; i++) {
            step(&g, NONE);
            CHECK(!inside_road(&g) && g.player.y >= last_y);    /* 只會往下，不會被拉回去 */
            last_y = g.player.y;
        }
        CHECK(g.player.on_ground && g.player.y == GROUND_Y);

        g = start;
        step(&g, JUMP);
        steps(&g, NONE, 60);
        CHECK(g.player.on_ground && g.player.y == top);

        g = start;
        g.player.y = GROUND_Y;
        steps(&g, NONE, 1 + (int)(20.0f / (speed * TICK)));
        step(&g, JUMP);
        steps(&g, NONE, 60);
        CHECK(g.player.on_ground && g.player.y == top);
    }
}

/* 亂按一通，身體也不能和道路重疊 */
static void test_never_inside_road(void)
{
    int inside = 0, upper = 0;
    uint32_t r = 12345;
    for (uint32_t seed = 1; seed <= 50; seed++) {
        GameState g = new_run(seed);
        g.invincible_time = 1e6f;
        for (int i = 0; i < 60 * 180; i++) {
            r = r * 1664525u + 1013904223u;
            step(&g, (GameInput){ .jump_pressed = (r >> 16) % 12 == 0, .duck_held = (r >> 24) % 4 == 0 });
            if (inside_road(&g)) inside++;
            if (g.player.on_ground && g.player.y != GROUND_Y) upper++;
        }
    }
    CHECK(inside == 0);
    CHECK(upper > 0);
}

static void test_coins(void)
{
    GameState g = new_run(1);
    clear_world(&g);
    g.coins[0] = (Coin){ .active = true, .x = PLAYER_X + 20, .y = GROUND_Y - 20 };
    step(&g, NONE);
    CHECK(g.run_coins == 1 && g.progress.coins == 1);
    CHECK(game_take_events(&g) & EVENT_COIN);
    steps(&g, NONE, 10);
    CHECK(g.progress.coins == 1);               /* 只能撿一次 */
}

static void test_score_and_speed(void)
{
    GameState g = new_run(1);
    clear_world(&g);
    int milestones = 0;
    float last = g.speed;
    int ticks = (int)((SPEED_MAX - SPEED_START) / SPEED_GAIN / TICK) + 60;      /* 到最高速再多跑 1 秒 */
    for (int i = 0; i < ticks; i++) {
        step(&g, NONE);
        if (game_take_events(&g) & EVENT_MILESTONE) milestones++;
        if (g.speed < last || g.speed > SPEED_MAX) CHECK(!"speed out of range");
        last = g.speed;
    }
    CHECK(g.speed == SPEED_MAX);
    CHECK(g.score == (int)(g.distance / PX_PER_METER));
    CHECK(milestones == g.score / MILESTONE_METERS);
}

static void test_pause(void)
{
    GameState g = new_run(3);
    steps(&g, NONE, 30);
    step(&g, PAUSE);
    CHECK(g.phase == PHASE_PAUSED);

    GameState before = g;
    steps(&g, DUCK, 100);
    before.phase_time = g.phase_time;           /* 只有畫面計時可以變 */
    CHECK(memcmp(&before, &g, sizeof g) == 0);

    step(&g, PAUSE);
    CHECK(g.phase == PHASE_PLAYING);
    step(&g, BACK);
    CHECK(g.phase == PHASE_PAUSED);             /* ESC 先暫停 */
    step(&g, BACK);
    CHECK(g.phase == PHASE_MENU);               /* 再按才回主畫面 */
    CHECK(g.progress.high_score == before.score);
}

static void test_restart(void)
{
    GameState g = new_run(1);
    g.distance = 150 * PX_PER_METER;
    g.progress.coins = 7;
    g.run_coins = 7;
    kill_player(&g);
    CHECK(g.phase == PHASE_GAME_OVER);
    CHECK(g.progress.high_score == 150 && g.new_record);

    step(&g, JUMP);
    CHECK(g.phase == PHASE_GAME_OVER);          /* 太快按不算 */
    while (g.phase_time < RESTART_DELAY) step(&g, NONE);
    step(&g, JUMP);                             /* 提示一出現就按，要有反應 */
    CHECK(g.phase == PHASE_PLAYING);
    CHECK(g.score == 0 && g.run_coins == 0 && g.speed == SPEED_START);
    CHECK(g.progress.high_score == 150 && g.progress.coins == 7);
    CHECK(!g.obstacles[0].active);

    kill_player(&g);
    CHECK(g.progress.high_score == 150 && !g.new_record);   /* 較低分不覆蓋 */
    steps(&g, NONE, 35);
    step(&g, BACK);
    CHECK(g.phase == PHASE_MENU);
}

static void test_same_seed_same_run(void)
{
    GameState a = new_run(42), b = new_run(42), c = new_run(43);
    a.invincible_time = b.invincible_time = c.invincible_time = 1e6f;
    steps(&a, NONE, 3000);
    steps(&b, NONE, 3000);
    steps(&c, NONE, 3000);
    CHECK(memcmp(&a, &b, sizeof a) == 0);
    CHECK(memcmp(a.obstacles, c.obstacles, sizeof a.obstacles) != 0);
}

/* ---------- 生成規則：10,000 組障礙，速度涵蓋最慢到最快 ---------- */

static bool coin_touches_obstacle(const GameState *g)
{
    for (int i = 0; i < MAX_COINS; i++) {
        const Coin *c = &g->coins[i];
        if (!c->active) continue;
        for (int j = 0; j < MAX_OBSTACLES; j++) {
            const Obstacle *o = &g->obstacles[j];
            if (o->active &&
                c->x + COIN_RADIUS > o->x && c->x - COIN_RADIUS < o->x + o->w &&
                c->y + COIN_RADIUS > o->y && c->y - COIN_RADIUS < o->y + o->h) return true;
        }
    }
    return false;
}

static bool is_duck_only(const Obstacle *o)
{
    return o->type == OBSTACLE_HANGING || o->type == OBSTACLE_TRAP_ABOVE;
}

/* 一串連續蹲下障礙中，與前一個的間隔秒數；不屬於任何一串或是第一個則回傳 0 */
static float run_gap_seconds(const GameState *g, const Obstacle *o)
{
    if (!is_duck_only(o)) return 0.0f;
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        const Obstacle *b = &g->obstacles[i];
        float gap = o->x - (b->x + b->w);
        if (b->active && b->type == o->type && b->floor_y == o->floor_y &&
            gap > 0.0f && gap < g->speed * 0.65f) return gap / g->speed;
    }
    return 0.0f;
}

/* 同一層相鄰障礙的最小間距（兩個都只能蹲的不算，一直蹲著就能過），以目前速度換算成秒。
 * 越早生成的障礙是以較慢的速度計算間距，所以會略小於 GAP_SECONDS。 */
static float smallest_gap_seconds(const GameState *g)
{
    float smallest = 1e9f;
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        for (int j = 0; j < MAX_OBSTACLES; j++) {
            const Obstacle *a = &g->obstacles[i], *b = &g->obstacles[j];
            if (i == j || !a->active || !b->active || a->floor_y != b->floor_y || b->x < a->x) continue;
            if (is_duck_only(a) && is_duck_only(b)) continue;
            smallest = fminf(smallest, (b->x - (a->x + a->w)) / g->speed);
        }
    }
    return smallest;
}

static bool can_clear(const GameState *g, const Obstacle *o)
{
    if (o->y + o->h <= o->floor_y - BAR_BOTTOM) return true;    /* 蹲下或直接走過 */
    if (o->type == OBSTACLE_SPIKE) return true;                 /* 見 test_actions */
    if (o->type == OBSTACLE_WALL) return true;                  /* 按鍵破牆，見 test_wall */
    float above = 2.0f * sqrtf(2.0f * (JUMP_SPEED * JUMP_SPEED / (2.0f * GRAVITY)
                                       - (o->floor_y - o->y)) / GRAVITY);
    return o->w + PLAYER_STAND_W < g->speed * above;
}

/* 道路範圍內：上層障礙不超出路面，下層只能有吊掛障礙、尖刺和橫桿；後兩種只在下層。 */
static bool fits_roads(const GameState *g, const Obstacle *o)
{
    for (int i = 0; i < MAX_ROADS; i++) {
        const Road *r = &g->roads[i];
        if (!r->active || o->x + o->w < r->x || o->x > r->x + r->w) continue;
        /* 離路面前緣要有反應時間；上層障礙離路面後緣也是，才來得及跳過洞 */
        float margin = 0.75f * g->speed;
        bool  upper = o->floor_y == r->y;
        bool  inside = o->x - r->x > margin && o->x + o->w + (upper ? margin : 0.0f) < r->x + r->w;
        bool lower_type = o->type == OBSTACLE_SPIKE || o->type == OBSTACLE_BAR ||
                           (o->type == OBSTACLE_HANGING && o->y >= r->y + ROAD_THICKNESS);
        return inside && (upper ? o->type < OBSTACLE_SPIKE : lower_type);
    }
    return o->floor_y == GROUND_Y && (o->type < OBSTACLE_SPIKE || is_trap(o) || o->type == OBSTACLE_WALL);
}

/* 道路生成的那一步新增了哪幾層的金幣：1 上層，2 下層，3 兩層都有，0 沒有 */
static int road_coin_layers(const GameState *before, const GameState *after)
{
    int layers = 0;
    for (int i = 0; i < MAX_COINS; i++) {
        if (!after->coins[i].active || before->coins[i].active) continue;
        layers |= after->coins[i].y < GROUND_Y - ROAD_HEIGHT ? 1 : 2;
    }
    return layers;
}

static int new_coins(const GameState *before, const GameState *after)
{
    int count = 0;
    for (int i = 0; i < MAX_COINS; i++) {
        /* 同一格可能在同一步被回收再使用，此時金幣會跳到更右邊 */
        bool reused = after->coins[i].x > before->coins[i].x;
        count += after->coins[i].active && (!before->coins[i].active || reused);
    }
    return count;
}

static void test_spawn_rules(void)
{
    int spawned = 0, roads = 0, bad_width = 0, bad_coin = 0, bad_road = 0, traps = 0, bad_trap = 0, in_runs = 0, spaced = 0;
    int walls = 0;
    int max_coins = 0, max_obstacles = 0, by_type[OBSTACLE_TYPE_COUNT] = {0}, by_action[3][3] = {{0}}, by_layers[4] = {0}, by_holes[ROAD_HOLES_MAX + 1] = {0};
    float smallest_gap = 1e9f, road_seconds = 0.0f, seconds = 0.0f;

    for (uint32_t seed = 1; spawned < 10000; seed++) {
        GameState g = new_run(seed);
        g.invincible_time = 1e6f;
        g.next_item_distance = 1e30f;           /* 道具另外測，免得磁鐵把金幣吸到障礙上 */

        for (int i = 0; i < 60 * 120; i++) {
            static GameState before;
            before = g;
            step(&g, NONE);
            seconds += TICK;

            bool changed = false;
            int sections = 0;
            for (int n = 0; n < MAX_ROADS; n++) {
                if (!g.roads[n].active || before.roads[n].active) continue;
                sections++;
                road_seconds += g.roads[n].w / g.speed;
            }
            if (sections > 0) {
                roads++;
                by_layers[road_coin_layers(&before, &g)]++;
                by_holes[sections - 1]++;
            }
            for (int n = 0; n < MAX_OBSTACLES; n++) {
                const Obstacle *o = &g.obstacles[n];
                if (!o->active || before.obstacles[n].active) continue;
                changed = true;
                spawned++;
                by_type[o->type]++;
                float run_gap = run_gap_seconds(&g, o);
                if (run_gap > 0.0f) {
                    in_runs++;
                    if (run_gap > 0.3f) spaced++;
                } else if (o->type == OBSTACLE_WALL) {
                    walls++;
                } else if (is_trap(o)) {
                    traps++;
                    if (o->hidden != 1.0f || new_coins(&before, &g) < TRAP_COINS) bad_trap++;
                } else if (g.score >= VARIETY_MIN_METERS) {
                    int lane = o->floor_y != GROUND_Y ? 1 : sections > 0 ? 2 : 0;
                    bool low = o->floor_y - (o->y + o->h) < BAR_BOTTOM;
                    by_action[lane][low ? 0 : o->type == OBSTACLE_HANGING ? 1 : 2]++;
                }
                if (!can_clear(&g, o)) bad_width++;
                if (!fits_roads(&g, o)) bad_road++;
            }
            if (!changed) continue;

            smallest_gap = fminf(smallest_gap, smallest_gap_seconds(&g));
            if (coin_touches_obstacle(&g)) bad_coin++;
            int coins = 0, obstacles = 0;
            for (int n = 0; n < MAX_COINS; n++) coins += g.coins[n].active;
            for (int n = 0; n < MAX_OBSTACLES; n++) obstacles += g.obstacles[n].active;
            if (coins > max_coins) max_coins = coins;
            if (obstacles > max_obstacles) max_obstacles = obstacles;
        }
    }
    CHECK(smallest_gap > 0.75f);                /* 滯空 0.64 秒，還有時間反應 */
    CHECK(bad_width == 0);
    CHECK(bad_coin == 0);
    CHECK(bad_road == 0);
    CHECK(bad_trap == 0);                       /* 每個陷阱都有完整的金幣預告 */
    CHECK(spaced > in_runs / 4 && spaced < in_runs * 3 / 4);    /* 兩種都常出現 */
    printf("spawn: duck runs: %d tight gaps, %d gaps with standing coins\n", in_runs - spaced, spaced);
    printf("spawn: %d traps, one per %.0f s; one obstacle or run per %.2f s\n", traps,
           seconds / (float)traps, seconds / (float)(spawned - in_runs));
    CHECK(max_coins < MAX_COINS);               /* 陣列夠大，不會漏生 */
    CHECK(max_obstacles < MAX_OBSTACLES);
    CHECK(roads > 0);
    CHECK(by_layers[0] == 0);                   /* 每段道路至少一層有金幣 */
    for (int i = 1; i < 4; i++) CHECK(by_layers[i] > roads / 4);    /* 三種情況約各佔三分之一 */
    for (int i = 0; i < OBSTACLE_TYPE_COUNT; i++) CHECK(by_type[i] > 0);
    printf("spawn: %d walls, one per %.0f s\n", walls, seconds / (float)walls);
    static const char *lanes[3] = { "ground", "upper", "lower" };
    for (int i = 0; i < 3; i++) {               /* 每一層三類各約三分之一 */
        int total = by_action[i][0] + by_action[i][1] + by_action[i][2];
        for (int n = 0; n < 3; n++) CHECK(by_action[i][n] > total * 28 / 100 && by_action[i][n] < total * 39 / 100);
        printf("spawn: %s lane: jump %d%%, duck %d%%, either %d%%\n", lanes[i],
               100 * by_action[i][0] / total, 100 * by_action[i][1] / total, 100 * by_action[i][2] / total);
    }
    for (int i = 0; i <= ROAD_HOLES_MAX; i++) CHECK(by_holes[i] > 0);
    printf("spawn: %d obstacles (small %d, large %d, flying %d, hanging %d, spike %d, bar %d), smallest gap %.2f s\n",
           spawned, by_type[0], by_type[1], by_type[2], by_type[3], by_type[4], by_type[5], smallest_gap);
    printf("spawn: at most %d obstacles and %d coins at once; %d roads, one per %.0f s, %.1f s long\n",
           max_obstacles, max_coins, roads, seconds / (float)roads, road_seconds / (float)roads);
    printf("spawn: road coins: upper only %d, lower only %d, both %d\n", by_layers[1], by_layers[2], by_layers[3]);
    printf("spawn: roads with 0/1/2/3 holes: %d/%d/%d/%d\n", by_holes[0], by_holes[1], by_holes[2], by_holes[3]);
}

/* ---------- 地圖道具與角色購買 ---------- */

static int item_count(const GameState *g)
{
    int n = 0;
    for (int i = 0; i < MAX_ITEMS; i++) n += g->items[i].active;
    return n;
}

/* 道具：約每 500 公尺一個，只在一般地面，不和障礙、金幣重疊；磁鐵:護盾 在 2:1 到 3:1 之間 */
static void test_item_spawn(void)
{
    int magnets = 0, shields = 0, bad_place = 0, intervals = 0;
    float total_interval = 0.0f, min_interval = 1e9f, max_interval = 0.0f;

    for (uint32_t seed = 1; seed <= 40; seed++) {
        GameState g = new_run(seed);
        g.invincible_time = 1e6f;
        float last = -1.0f;
        for (int i = 0; i < 60 * 600; i++) {
            static GameState before;
            before = g;
            /* 不撿道具，才看得出原本的位置 */
            for (int n = 0; n < MAX_ITEMS; n++) if (g.items[n].active && g.items[n].x < PLAYER_X + 100.0f) g.items[n].active = false;
            step(&g, NONE);
            for (int n = 0; n < MAX_ITEMS; n++) {
                const Item *it = &g.items[n];
                if (!it->active || before.items[n].active) continue;
                if (it->type == ITEM_MAGNET) magnets++;
                else shields++;
                float at = g.distance / PX_PER_METER;
                if (last >= 0.0f) {
                    total_interval += at - last;
                    min_interval = fminf(min_interval, at - last);
                    max_interval = fmaxf(max_interval, at - last);
                    intervals++;
                }
                last = at;

                Box box = game_item_box(it);
                bool bad = it->y != GROUND_Y - PLAYER_STAND_H / 2.0f;
                for (int k = 0; k < MAX_OBSTACLES; k++) {
                    const Obstacle *o = &g.obstacles[k];
                    if (o->active && box.x < o->x + o->w + 20.0f && o->x - 20.0f < box.x + box.w) bad = true;
                }
                for (int k = 0; k < MAX_ROADS; k++) {
                    const Road *rd = &g.roads[k];
                    if (rd->active && box.x < rd->x + rd->w && rd->x < box.x + box.w) bad = true;
                }
                for (int k = 0; k < MAX_COINS; k++) {
                    const Coin *c = &g.coins[k];
                    if (c->active && fabsf(c->x - it->x) < ITEM_SIZE && fabsf(c->y - it->y) < ITEM_SIZE) bad = true;
                }
                if (bad) bad_place++;
            }
        }
    }
    CHECK(bad_place == 0);
    CHECK(intervals > 100);
    /* 固定刻度：經過上層道路時要等道路結束才放，下一個就會比較近 */
    CHECK(min_interval > ITEM_INTERVAL_METERS * 0.4f && max_interval < ITEM_INTERVAL_METERS * 1.6f);
    CHECK(total_interval / (float)intervals < ITEM_INTERVAL_METERS * 1.05f);
    printf("items: %d spawned, one per %.0f m on average, %.0f to %.0f m apart\n",
           intervals + 40, total_interval / (float)intervals, min_interval, max_interval);

    /* 比例：讓每個一般障礙後面都放道具，快速取得大量樣本 */
    magnets = shields = 0;
    GameState g = new_run(7);
    g.invincible_time = 1e6f;
    for (int i = 0; i < 60 * 6000; i++) {
        g.next_item_distance = -1e30f;
        static GameState before;
        before = g;
        for (int n = 0; n < MAX_ITEMS; n++) if (g.items[n].x < PLAYER_X + 100.0f) g.items[n].active = false;
        step(&g, NONE);
        for (int n = 0; n < MAX_ITEMS; n++) {
            if (!g.items[n].active || before.items[n].active) continue;
            if (g.items[n].type == ITEM_MAGNET) magnets++;
            else shields++;
        }
    }
    float ratio = (float)magnets / (float)shields;
    CHECK(magnets + shields > 1000);
    CHECK(ratio >= 2.0f && ratio <= 3.0f);
    printf("items: magnet %d, shield %d, ratio %.2f : 1\n", magnets, shields, ratio);
}

static void put_item(GameState *g, int slot, ItemType type, float x)
{
    g->items[slot] = (Item){ .active = true, .type = type, .x = x, .y = GROUND_Y - PLAYER_STAND_H / 2.0f };
}

/* 磁鐵：撿到持續一段時間，再撿重新計時；畫面上的金幣都會飛過來，畫面外的不會 */
static void test_magnet(void)
{
    GameState g = new_run(1);
    clear_world(&g);
    put_item(&g, 0, ITEM_MAGNET, PLAYER_X + 60.0f);
    game_take_events(&g);
    while (g.items[0].active) step(&g, NONE);
    CHECK(game_take_events(&g) & EVENT_ITEM);
    CHECK(g.magnet_time > MAGNET_SECONDS - 0.1f);
    CHECK(item_count(&g) == 0);

    /* 用陣列最後面的欄位：前面的會被地面鋪的金幣重複使用 */
    Coin *high = &g.coins[MAX_COINS - 1], *far = &g.coins[MAX_COINS - 2], *outside = &g.coins[MAX_COINS - 3];
    *high = (Coin){ .active = true, .x = 300.0f, .y = 60.0f };                  /* 範圍內的高處，跳不到也吸得到 */
    *far = (Coin){ .active = true, .x = 900.0f, .y = GROUND_Y - 200.0f };       /* 還在範圍外 */
    *outside = (Coin){ .active = true, .x = LOGIC_WIDTH + 400.0f, .y = 60.0f }; /* 畫面外 */
    steps(&g, NONE, 10);
    CHECK(high->y > 60.0f);                     /* 已經開始飛 */
    CHECK(far->active && far->y == GROUND_Y - 200.0f);      /* 先停在原處，出現一下才飛 */
    CHECK(outside->active && outside->y == 60.0f);
    steps(&g, NONE, 150);
    CHECK(!high->active && !far->active);

    {
        /* 磁鐵結束時還在飛的金幣，會飛完被撿到；還沒起飛的留在原處 */
        GameState h = new_run(1);
        clear_world(&h);
        h.magnet_time = 2.0f * TICK;
        h.coins[0] = (Coin){ .active = true, .x = PLAYER_X + 300.0f, .y = 60.0f };      /* 範圍內，起飛 */
        h.coins[1] = (Coin){ .active = true, .x = PLAYER_X + 700.0f, .y = 60.0f };      /* 範圍外 */
        steps(&h, NONE, 2);
        CHECK(h.magnet_time == 0.0f && h.coins[0].pulled && !h.coins[1].pulled);
        float flying_y = h.coins[0].y;
        steps(&h, NONE, 60);
        CHECK(!h.coins[0].active);
        CHECK(h.coins[1].active && h.coins[1].y == 60.0f);
        CHECK(flying_y > 60.0f);
    }

    steps(&g, NONE, (int)((MAGNET_SECONDS - 3.0f) / TICK));
    CHECK(g.magnet_time > 0.0f && g.magnet_time < 3.0f);
    put_item(&g, 0, ITEM_MAGNET, PLAYER_X + 60.0f);         /* 重新計時 */
    while (g.items[0].active) step(&g, NONE);
    CHECK(g.magnet_time > MAGNET_SECONDS - 0.1f);
    steps(&g, NONE, (int)(MAGNET_SECONDS / TICK) + 2);
    CHECK(g.magnet_time == 0.0f);

    /* 已經生成、還藏著的陷阱，磁鐵一開始就刺出，因為預告的金幣會被吸走 */
    g = new_run(1);
    clear_world(&g);
    g.obstacles[0] = (Obstacle){ .active = true, .type = OBSTACLE_TRAP_BELOW, .count = 1, .hidden = 1.0f,
                                 .x = 800.0f, .y = GROUND_Y - TRAP_H, .w = TRAP_W, .h = TRAP_H, .floor_y = GROUND_Y };
    g.magnet_time = MAGNET_SECONDS;
    steps(&g, NONE, 12);
    CHECK(g.obstacles[0].hidden == 0.0f);
}

/* 磁鐵：剛撿到就鋪滿畫面上的地面，之後每走一枚金幣的距離就吃到一枚 */
static void test_magnet_paves_ground(void)
{
    GameState g = new_run(3);
    clear_world(&g);
    put_item(&g, 0, ITEM_MAGNET, PLAYER_X + 60.0f);
    while (g.items[0].active) step(&g, NONE);

    int on_ground = 0;
    for (int i = 0; i < MAX_COINS; i++) on_ground += g.coins[i].active && g.coins[i].y == GROUND_Y - PLAYER_STAND_H / 2.0f;
    CHECK(on_ground > (int)((LOGIC_WIDTH - PLAYER_X) / COIN_SPACING) * 8 / 10);

    float start = g.distance;
    int   coins = g.run_coins, gaps = 0, since_last = 0;
    while (g.magnet_time > 0.0f) {
        int before = g.run_coins;
        step(&g, NONE);
        since_last = g.run_coins > before ? 0 : since_last + 1;
        if ((float)since_last * TICK * g.speed > 2.0f * COIN_SPACING) gaps++;   /* 超過兩枚的距離沒吃到 */
    }
    float steps_taken = (g.distance - start) / COIN_SPACING;
    CHECK(g.run_coins - coins >= (int)(steps_taken * 0.9f));
    CHECK(gaps == 0);
    printf("magnet: %d coins in %.0f s over %.0f coin spacings\n", g.run_coins - coins, MAGNET_SECONDS, steps_taken);

    /* 有障礙的地方不放 */
    g = new_run(3);
    clear_world(&g);
    g.obstacles[0] = (Obstacle){ .active = true, .type = OBSTACLE_SMALL, .count = 1, .x = 600.0f,
                                 .y = GROUND_Y - SMALL_H, .w = SMALL_W, .h = SMALL_H, .floor_y = GROUND_Y };
    g.magnet_time = MAGNET_SECONDS;
    for (int i = 0; i < 30; i++) {
        g.obstacles[1] = g.obstacles[0];
        g.obstacles[1].x = LOGIC_WIDTH - 20.0f;     /* 剛出現在右邊的障礙 */
        step(&g, NONE);
    }
    CHECK(!coin_touches_obstacle(&g));
}

/* 磁鐵期間：沒有陷阱，每個一般障礙後面都有金幣，道路上下層都有金幣 */
static void test_magnet_spawns(void)
{
    int ground = 0, ground_with_coins = 0, traps = 0, roads = 0, roads_both = 0;
    for (uint32_t seed = 1; seed <= 20; seed++) {
        GameState g = new_run(seed);
        g.invincible_time = 1e6f;
        g.next_item_distance = 1e30f;
        for (int i = 0; i < 60 * 240; i++) {
            static GameState before;
            g.magnet_time = 1e6f;
            /* 金幣先移走再比較，才分得出新生成的 */
            for (int n = 0; n < MAX_COINS; n++) g.coins[n].active = false;
            before = g;
            step(&g, NONE);
            bool new_road = false, new_ground = false;
            for (int n = 0; n < MAX_ROADS; n++) new_road |= g.roads[n].active && !before.roads[n].active;
            for (int n = 0; n < MAX_OBSTACLES; n++) {
                const Obstacle *o = &g.obstacles[n];
                if (!o->active || before.obstacles[n].active) continue;
                if (is_trap(o)) traps++;
                if (o->floor_y == GROUND_Y && o->type < OBSTACLE_SPIKE && !new_road) new_ground = true;
            }
            for (int n = 0; n < MAX_COINS; n++) {     /* 地面鋪的金幣另外測，這裡只看生成的 */
                if (g.coins[n].active && !before.coins[n].active && g.coins[n].x <= LOGIC_WIDTH) g.coins[n].active = false;
            }
            if (new_road) {
                roads++;
                if (road_coin_layers(&before, &g) == 3) roads_both++;
            } else if (new_ground) {
                ground++;
                if (new_coins(&before, &g) > 0) ground_with_coins++;
            }
        }
    }
    CHECK(traps == 0);
    CHECK(ground > 100 && ground_with_coins == ground);
    CHECK(roads > 10 && roads_both == roads);
    printf("magnet: %d ground spawns and %d roads, all with coins\n", ground, roads);
}

/* 護盾：撿到後擋下一次碰撞，之後無敵一下；最多一層；用完再撞就結束 */
static void test_shield(void)
{
    GameState g = new_run(1);
    clear_world(&g);
    put_item(&g, 0, ITEM_SHIELD, PLAYER_X + 60.0f);
    put_item(&g, 1, ITEM_SHIELD, PLAYER_X + 200.0f);
    while (g.items[0].active) step(&g, NONE);
    CHECK(g.shield_ready);
    CHECK(g.shield_time > 0.0f && g.shield_time <= SHIELD_POP_SECONDS);
    float pop_time = g.shield_time;
    step(&g, PAUSE);
    CHECK(g.phase == PHASE_PAUSED && g.shield_time == pop_time);
    step(&g, PAUSE);
    CHECK(g.phase == PHASE_PLAYING && g.shield_time == pop_time);
    step(&g, NONE);
    CHECK(g.shield_time < pop_time);
    while (g.items[1].active) step(&g, NONE);
    CHECK(g.shield_ready);                      /* 第二個沒有效果 */

    /* 撞上一面牆：護盾擋下，穿過去 */
    g.obstacles[0] = (Obstacle){ .active = true, .type = OBSTACLE_WALL, .count = 1, .x = PLAYER_X + 100.0f,
                                 .w = WALL_W, .h = GROUND_Y, .floor_y = GROUND_Y };
    game_take_events(&g);
    steps(&g, NONE, 30);
    CHECK(g.phase == PHASE_PLAYING);
    CHECK(!g.shield_ready);
    CHECK(g.shield_time == 0.0f);
    CHECK(game_take_events(&g) & EVENT_SHIELD);
    steps(&g, NONE, 60);
    CHECK(g.phase == PHASE_PLAYING && g.invincible_time == 0.0f);

    g.obstacles[1] = (Obstacle){ .active = true, .type = OBSTACLE_SMALL, .count = 1, .x = PLAYER_X + 100.0f,
                                 .y = GROUND_Y - SMALL_H, .w = SMALL_W, .h = SMALL_H, .floor_y = GROUND_Y };
    steps(&g, NONE, 30);
    CHECK(g.phase == PHASE_GAME_OVER);
}

/* 跑到 meters 公尺後撞到障礙，結束這一局 */
static void run_to(GameState *g, int meters)
{
    clear_world(g);
    g->distance = (float)meters * PX_PER_METER + 1.0f;
    step(g, NONE);
    kill_player(g);
    while (g->phase_time < RESTART_DELAY) step(g, NONE);
}

/* 從主畫面或結束畫面進角色畫面，游標移到 id */
static void open_characters(GameState *g, CharacterId id)
{
    if (g->phase == PHASE_GAME_OVER) step(g, BACK);
    g->menu_cursor = MENU_CHARACTER;
    step(g, CONFIRM);
    CHECK(g->phase == PHASE_CHARACTER);
    while (g->character_cursor != (int)id) step(g, DOWN);
}

/* 角色：單局最高分達到門檻後，要到角色畫面按 Enter 才解鎖；解鎖不會自動改用；重玩後仍保留 */
static void test_unlock_characters(void)
{
    GameState g;
    game_init(&g, 1);
    open_characters(&g, CHARACTER_B);           /* B 還沒達到門檻 */
    CHECK(!shop_can_unlock(&g, CHARACTER_B));
    game_take_events(&g);
    step(&g, CONFIRM);
    CHECK(game_take_events(&g) == EVENT_DENIED);
    CHECK(g.progress.characters_unlocked == (1u << CHARACTER_A));
    CHECK(g.progress.character_selected == CHARACTER_A);
    step(&g, BACK);

    g.progress.coins = 1000;                    /* 金幣買不到角色 */
    g.menu_cursor = MENU_START;
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_PLAYING);
    run_to(&g, UNLOCK_METERS_B - 1);            /* 差一公尺 */
    CHECK(g.new_unlocks == 0 && !shop_can_unlock(&g, CHARACTER_B));
    CHECK(g.progress.coins >= 1000);

    step(&g, CONFIRM);                          /* 再玩一局，跑到門檻：只提示，不自動解鎖 */
    CHECK(g.phase == PHASE_PLAYING && g.new_unlocks == 0);
    game_take_events(&g);
    run_to(&g, UNLOCK_METERS_B);
    CHECK(!(game_take_events(&g) & EVENT_UNLOCK));
    CHECK(g.new_unlocks == (1u << CHARACTER_B));
    CHECK(g.progress.characters_unlocked == (1u << CHARACTER_A));
    CHECK(shop_can_unlock(&g, CHARACTER_B) && !shop_can_unlock(&g, CHARACTER_C));
    CHECK(!shop_can_unlock(&g, CHARACTER_A));   /* A 一開始就有 */

    step(&g, CONFIRM);                          /* 下一局不再提示，但仍可以去解鎖 */
    run_to(&g, 10);
    CHECK(g.new_unlocks == 0 && shop_can_unlock(&g, CHARACTER_B));

    open_characters(&g, CHARACTER_B);           /* 按 Enter 解鎖 B */
    CHECK(g.unlock_fade[CHARACTER_B] == 0.0f);
    game_take_events(&g);
    step(&g, CONFIRM);
    CHECK(game_take_events(&g) == EVENT_UNLOCK);
    CHECK(g.progress.characters_unlocked & (1u << CHARACTER_B));
    CHECK(!shop_can_unlock(&g, CHARACTER_B));
    CHECK(g.progress.character_selected == CHARACTER_A);   /* 不自動改用 */
    CHECK(g.unlock_fade[CHARACTER_B] == UNLOCK_FADE_SECONDS);

    int ticks = 0;                              /* 淡出效果倒數到 0 就停 */
    while (g.unlock_fade[CHARACTER_B] > 0.0f && ticks < 1000) { step(&g, NONE); ticks++; }
    CHECK(fabsf((float)ticks * TICK - UNLOCK_FADE_SECONDS) <= 1.5f * TICK);
    step(&g, NONE);
    CHECK(g.unlock_fade[CHARACTER_B] == 0.0f);

    step(&g, CONFIRM);                          /* 再按一次才改用，沒有解鎖音效 */
    CHECK(g.progress.character_selected == CHARACTER_B);
    CHECK(!(game_take_events(&g) & EVENT_UNLOCK));
    step(&g, DOWN);                             /* C 還不行 */
    step(&g, CONFIRM);
    CHECK(game_take_events(&g) == EVENT_DENIED);
    CHECK(g.progress.character_selected == CHARACTER_B);
    CHECK(!(g.progress.characters_unlocked & (1u << CHARACTER_C)));

    step(&g, UP);                               /* 解鎖到一半離開，再進來時效果已清掉 */
    g.progress.characters_unlocked &= ~(1u << CHARACTER_B);
    g.progress.character_selected = CHARACTER_A;
    step(&g, CONFIRM);
    CHECK(g.unlock_fade[CHARACTER_B] > 0.0f);
    step(&g, BACK);
    open_characters(&g, CHARACTER_B);
    CHECK(g.unlock_fade[CHARACTER_B] == 0.0f);

    /* 一局跑到 C 的門檻，B 和 C 都可以解鎖，一個一個按 */
    game_init(&g, 2);
    step(&g, CONFIRM);
    run_to(&g, UNLOCK_METERS_C);
    CHECK(g.new_unlocks == ((1u << CHARACTER_B) | (1u << CHARACTER_C)));
    CHECK(g.progress.characters_unlocked == (1u << CHARACTER_A));
    open_characters(&g, CHARACTER_C);
    step(&g, CONFIRM);
    CHECK(g.progress.characters_unlocked == ((1u << CHARACTER_A) | (1u << CHARACTER_C)));
    CHECK(g.unlock_fade[CHARACTER_C] > 0.0f && g.unlock_fade[CHARACTER_B] == 0.0f);
    step(&g, UP);
    step(&g, CONFIRM);
    CHECK(g.progress.characters_unlocked == ((1u << CHARACTER_A) | (1u << CHARACTER_B) | (1u << CHARACTER_C)));

    /* 已經達到 B 的門檻後，下一局跑到 C 只提示 C */
    game_init(&g, 4);
    step(&g, CONFIRM);
    run_to(&g, UNLOCK_METERS_B);
    step(&g, CONFIRM);
    run_to(&g, UNLOCK_METERS_C);
    CHECK(g.new_unlocks == (1u << CHARACTER_C));

    /* 從暫停回主畫面也算一局結束 */
    game_init(&g, 3);
    step(&g, CONFIRM);
    clear_world(&g);
    g.distance = (float)UNLOCK_METERS_B * PX_PER_METER + 1.0f;
    step(&g, NONE);
    step(&g, PAUSE);
    step(&g, BACK);
    CHECK(g.phase == PHASE_MENU && shop_can_unlock(&g, CHARACTER_B));
    CHECK(g.progress.characters_unlocked == (1u << CHARACTER_A));

    CHECK(shop_unlock_meters(&g, CHARACTER_A) == 0 && shop_unlock_meters(&g, CHARACTER_C) == UNLOCK_METERS_C);
    CHECK(UNLOCK_METERS_B < UNLOCK_METERS_C);
}

/* 造型商店：金幣不足不能買也不扣款；買下直接戴上；已擁有不重複扣款；一次戴一個；再按一次取下 */
static void test_accessory_shop(void)
{
    GameState g;
    game_init(&g, 1);
    g.menu_cursor = MENU_SHOP;
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_SHOP && g.accessory_cursor == 0);

    step(&g, UP);                               /* 上下循環 */
    CHECK(g.accessory_cursor == ACCESSORY_COUNT - 1);
    step(&g, DOWN);
    CHECK(g.accessory_cursor == 0);
    step(&g, (GameInput){ .jump_pressed = true, .menu_down_pressed = true });   /* ↓ 不會被當成別的鍵 */
    CHECK(g.accessory_cursor == 1 && g.phase == PHASE_SHOP);
    step(&g, UP);

    /* 金幣不足：不扣款、沒有買到 */
    int red = shop_accessory_price(ACCESSORY_RED);
    g.progress.coins = red - 1;
    game_take_events(&g);
    step(&g, CONFIRM);
    CHECK(game_take_events(&g) == EVENT_DENIED);
    CHECK(g.progress.coins == red - 1);
    CHECK(!shop_owns_accessory(&g, ACCESSORY_RED) && g.progress.accessory_selected == ACCESSORY_NONE);

    /* 剛好夠：買下並戴上 */
    g.progress.coins = red;
    step(&g, CONFIRM);
    CHECK(game_take_events(&g) == EVENT_PURCHASE);
    CHECK(g.progress.coins == 0);
    CHECK(shop_owns_accessory(&g, ACCESSORY_RED) && g.progress.accessory_selected == ACCESSORY_RED);
    CHECK(g.buy_fade[ACCESSORY_RED] == UNLOCK_FADE_SECONDS);   /* 列表的遮罩開始淡出 */
    steps(&g, NONE, (int)(UNLOCK_FADE_SECONDS / TICK) + 2);
    CHECK(g.buy_fade[ACCESSORY_RED] == 0.0f);

    /* 再按一次取下，再按一次戴回，都不扣款 */
    step(&g, CONFIRM);
    CHECK(g.progress.accessory_selected == ACCESSORY_NONE && shop_owns_accessory(&g, ACCESSORY_RED));
    step(&g, CONFIRM);
    CHECK(g.progress.accessory_selected == ACCESSORY_RED);
    CHECK(g.progress.coins == 0 && !(game_take_events(&g) & (EVENT_PURCHASE | EVENT_DENIED)));

    /* 買第二個：換成戴新的，舊的仍擁有 */
    int yellow = shop_accessory_price(ACCESSORY_YELLOW);
    g.progress.coins = yellow + 5;
    step(&g, DOWN);
    step(&g, CONFIRM);
    CHECK(g.progress.coins == 5);
    CHECK(g.buy_fade[ACCESSORY_YELLOW] > 0.0f);
    CHECK(g.progress.accessory_selected == ACCESSORY_YELLOW);
    CHECK(shop_owns_accessory(&g, ACCESSORY_RED) && shop_owns_accessory(&g, ACCESSORY_YELLOW));
    step(&g, UP);                               /* 換回已擁有的紅色，不扣款 */
    step(&g, CONFIRM);
    CHECK(g.progress.accessory_selected == ACCESSORY_RED && g.progress.coins == 5);

    /* 價格都是正數，越後面越貴 */
    for (int id = 0; id < ACCESSORY_COUNT; id++) {
        CHECK(shop_accessory_price((AccessoryId)id) > 0);
        if (id > 0) CHECK(shop_accessory_price((AccessoryId)id) > shop_accessory_price((AccessoryId)(id - 1)));
    }

    /* 離開再進來，游標停在戴著的配件；配件不影響玩法，跑一局後仍保留 */
    step(&g, BACK);                             /* 淡出到一半離開，再進來時已清掉 */
    CHECK(g.phase == PHASE_MENU);
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_SHOP && g.accessory_cursor == ACCESSORY_RED);
    CHECK(g.buy_fade[ACCESSORY_YELLOW] == 0.0f);
    step(&g, BACK);
    g.menu_cursor = MENU_START;
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_PLAYING);
    run_to(&g, 10);
    CHECK(g.progress.accessory_selected == ACCESSORY_RED);
    CHECK(g.progress.accessories_unlocked == ((1u << ACCESSORY_RED) | (1u << ACCESSORY_YELLOW)));

    /* 沒戴時進來，游標停在第一個 */
    step(&g, BACK);
    g.progress.accessory_selected = ACCESSORY_NONE;
    g.menu_cursor = MENU_SHOP;
    step(&g, CONFIRM);
    CHECK(g.accessory_cursor == 0);
}

/* ---------- 角色技能 ---------- */

/* 選用 who 開始一局（直接解鎖） */
static GameState skill_run(uint32_t seed, CharacterId who)
{
    GameState g;
    game_init(&g, seed);
    g.progress.characters_unlocked |= 1u << who;
    g.progress.character_selected = who;
    step(&g, CONFIRM);
    return g;
}

static Obstacle ground_block(float x)
{
    return (Obstacle){ .active = true, .type = OBSTACLE_SMALL, .count = 1, .x = x,
                       .y = GROUND_Y - SMALL_H, .w = SMALL_W, .h = SMALL_H, .floor_y = GROUND_Y };
}

static int active_coins(const GameState *g)
{
    int n = 0;
    for (int i = 0; i < MAX_COINS; i++) n += g->coins[i].active;
    return n;
}

/* 能量：A 沒有；B、C 每跑 SKILL_ENERGY_METERS 公尺集滿並自動發動，技能期間不累積 */
static void test_skill_energy(void)
{
    CHECK(game_skill_seconds(CHARACTER_A) == 0.0f);
    CHECK(game_skill_seconds(CHARACTER_B) == SKILL_B_SECONDS && game_skill_seconds(CHARACTER_C) == SKILL_C_SECONDS);

    GameState g = skill_run(1, CHARACTER_A);
    clear_world(&g);
    unsigned events = 0;
    while (g.score < SKILL_ENERGY_METERS + 50) {
        step(&g, NONE);
        events |= game_take_events(&g);
    }
    CHECK(!(events & EVENT_SKILL) && g.skill_energy == 0.0f && !game_skill_active(&g));

    for (CharacterId who = CHARACTER_B; who <= CHARACTER_C; who++) {
        g = skill_run(1, who);
        clear_world(&g);
        game_take_events(&g);
        float start = g.distance, last = 0.0f;
        bool  rising = true;
        while (!(game_take_events(&g) & EVENT_SKILL) && g.score < 2 * SKILL_ENERGY_METERS) {
            if (g.skill_energy < last) rising = false;
            last = g.skill_energy;
            step(&g, NONE);
        }
        float meters = (g.distance - start) / PX_PER_METER;
        CHECK(rising && last > 0.99f);
        CHECK(fabsf(meters - (float)SKILL_ENERGY_METERS) < 1.0f);      /* 剛好跑滿就發動 */
        CHECK(game_skill_active(&g) && g.skill_energy == 0.0f);
        CHECK(g.skill_time > game_skill_seconds(who) - 2.0f * TICK);
        CHECK(game_dashing(&g) == (who == CHARACTER_C));

        int ticks = 0;
        while (game_skill_active(&g)) {
            CHECK(g.skill_energy == 0.0f);      /* 技能期間不累積 */
            step(&g, NONE);
            ticks++;
        }
        CHECK(fabsf((float)ticks * TICK - game_skill_seconds(who)) < 2.0f * TICK);
        steps(&g, NONE, 60);
        CHECK(g.phase == PHASE_PLAYING && g.skill_energy > 0.0f && !game_skill_active(&g));

        /* 新的一局能量歸零 */
        g.skill_energy = 0.5f;
        kill_player(&g);
        while (g.phase_time < RESTART_DELAY) step(&g, NONE);
        step(&g, CONFIRM);
        CHECK(g.phase == PHASE_PLAYING && g.skill_energy == 0.0f && !game_skill_active(&g));
    }
}

/* B：畫面上的障礙（含牆、藏著的陷阱）變成金幣，畫面外的進入畫面才變；期間有磁鐵、不會撞到 */
static void test_skill_b(void)
{
    GameState g = skill_run(1, CHARACTER_B);
    clear_world(&g);
    g.obstacles[0] = ground_block(PLAYER_X + 10.0f);                   /* 已經撞上 */
    g.obstacles[1] = ground_block(PLAYER_X + 300.0f);
    g.obstacles[2] = make_wall(700.0f);
    g.obstacles[3] = (Obstacle){ .active = true, .type = OBSTACLE_TRAP_BELOW, .count = 1, .hidden = 1.0f,
                                 .x = 820.0f, .y = GROUND_Y - TRAP_H, .w = TRAP_W, .h = TRAP_H, .floor_y = GROUND_Y };
    g.obstacles[4] = ground_block(LOGIC_WIDTH + 200.0f);               /* 畫面外 */
    g.skill_energy = 1.0f;
    game_take_events(&g);
    step(&g, NONE);
    unsigned events = game_take_events(&g);
    CHECK((events & EVENT_SKILL) && (events & EVENT_SHATTER));
    CHECK(g.phase == PHASE_PLAYING && game_skill_active(&g) && !game_dashing(&g));
    for (int i = 0; i < 4; i++) {
        CHECK(g.obstacles[i].active && g.obstacles[i].shattered && !game_obstacle_solid(&g.obstacles[i]));
    }
    CHECK(g.obstacles[3].hidden == 0.0f);      /* 藏著的陷阱整個炸出來 */
    CHECK(!game_wall_armed(&g, &g.obstacles[2]));
    CHECK(game_obstacle_solid(&g.obstacles[4]));
    CHECK(active_coins(&g) > 10);

    /* 炸開的粒子跟著地面捲動，SHATTER_SECONDS 後消失 */
    float shatter_x = g.obstacles[1].x;
    int   shatter_ticks = 0;
    while (g.obstacles[1].active && shatter_ticks < 60) {
        step(&g, NONE);
        shatter_ticks++;
    }
    CHECK(!g.obstacles[1].active && fabsf((float)shatter_ticks * TICK - SHATTER_SECONDS) < 2.0f * TICK);
    CHECK(g.obstacles[1].x < shatter_x);

    bool alive = true, waited = true;
    int  coins = g.run_coins;
    while (game_skill_active(&g)) {
        /* 直到結束前一刻，每一刻都放一個在身上 */
        if (g.skill_time > 1.5f * TICK) g.obstacles[5] = ground_block(PLAYER_X + 5.0f);
        step(&g, NONE);
        alive = alive && g.phase == PHASE_PLAYING;
        if (game_obstacle_solid(&g.obstacles[4]) && g.obstacles[4].x < LOGIC_WIDTH) waited = false;
    }
    CHECK(alive && waited && !g.obstacles[4].active);                   /* 進入畫面就變，炸完消失 */
    CHECK(g.run_coins - coins > 50);           /* 磁鐵效果：地面鋪滿並吸過來 */
    CHECK(g.magnet_time == 0.0f);              /* 不是道具的磁鐵 */

    g.obstacles[5] = ground_block(PLAYER_X + 5.0f);                     /* 結束後照常會撞 */
    step(&g, NONE);
    CHECK(g.phase == PHASE_GAME_OVER);
}

static bool any_obstacle_between(const GameState *g, float from, float to)
{
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        const Obstacle *o = &g->obstacles[i];
        if (game_obstacle_solid(o) && o->x < to && o->x + o->w > from) return true;
    }
    return false;
}

/* C：飛到衝刺高度、加速、無敵、不能操作；結束後落地的位置與之後 DASH_SAFE_SECONDS 內沒有障礙 */
static void test_skill_c(void)
{
    float dash_y = GROUND_Y - DASH_HEIGHT;
    GameState g = skill_run(1, CHARACTER_C);
    clear_world(&g);
    g.skill_energy = 1.0f;
    step(&g, DUCK);
    CHECK(game_dashing(&g) && !g.player.on_ground && !g.player.ducking);

    game_take_events(&g);
    for (int i = 0; i < 30; i++) {
        step(&g, (GameInput){ .jump_pressed = true, .duck_held = true, .wall_pressed = true });
    }
    CHECK(!(game_take_events(&g) & (EVENT_JUMP | EVENT_WALL_BREAK)));
    CHECK(g.player.y == dash_y && !g.player.ducking);

    /* 速度加倍，但 speed 照常增加 */
    float distance = g.distance, speed = g.speed;
    step(&g, NONE);
    CHECK(fabsf(g.distance - distance - (speed + SPEED_GAIN * TICK) * TICK * DASH_SPEED_SCALE) < 0.01f);

    /* 穿過障礙與牆，按鍵沒有作用 */
    g.obstacles[0] = make_wall(PLAYER_X + 100.0f);
    g.obstacles[1] = (Obstacle){ .active = true, .type = OBSTACLE_HANGING, .count = 1, .x = PLAYER_X + 200.0f,
                                 .y = 0.0f, .w = HANGING_W, .h = GROUND_Y - FLYING_MID, .floor_y = GROUND_Y };
    g.obstacles[2] = (Obstacle){ .active = true, .count = 1, .x = PLAYER_X, .y = dash_y - 60.0f, .w = 80.0f, .h = 80.0f };
    game_take_events(&g);
    steps(&g, JUMP, 40);
    CHECK(g.phase == PHASE_PLAYING && game_dashing(&g));
    CHECK(game_take_events(&g) & EVENT_KNOCK);
    for (int i = 0; i < 3; i++) CHECK(!g.obstacles[i].active || g.obstacles[i].knocked);

    /* 防護罩：中間最突出，上下兩端接到畫面頂端與地面 */
    float shield_x = PLAYER_X + PLAYER_STAND_W / 2.0f;
    CHECK(fabsf(game_dash_shield_x(GROUND_Y / 2.0f) - (shield_x + DASH_SHIELD_REACH)) < 0.01f);
    CHECK(game_dash_shield_x(0.0f) == shield_x && game_dash_shield_x(GROUND_Y) == shield_x);
    CHECK(game_dash_shield_x(100.0f) < game_dash_shield_x(200.0f));
    CHECK(game_dash_shield_x(GROUND_Y - 100.0f) < game_dash_shield_x(GROUND_Y - 200.0f));

    /* 碰到防護罩就飛走，還碰不到玩家；同樣的 x 在畫面頂端的還沒碰到圓弧 */
    clear_world(&g);
    float ahead = shield_x + DASH_SHIELD_REACH - 30.0f;
    g.obstacles[0] = (Obstacle){ .active = true, .type = OBSTACLE_FLYING, .count = 1, .x = ahead,
                                 .y = GROUND_Y / 2.0f - 16.0f, .w = FLYING_W, .h = FLYING_H, .floor_y = GROUND_Y };
    g.obstacles[1] = g.obstacles[0];
    g.obstacles[1].y = 0.0f;
    step(&g, NONE);
    CHECK(g.obstacles[0].knocked && !g.obstacles[1].knocked);
    CHECK(ahead > PLAYER_X + PLAYER_STAND_W);

    /* 碰到防護罩的障礙都被撞飛，地面上矮的也會碰到：往右上飛、旋轉，飛出畫面就消失。
     * 被撞飛的牆不能再破。 */
    clear_world(&g);
    g.obstacles[0] = ground_block(PLAYER_X + 60.0f);
    g.obstacles[1] = make_wall(PLAYER_X + 150.0f);
    g.obstacles[2] = ground_block(PLAYER_X + 400.0f);
    float wall_y = g.obstacles[1].y;
    game_take_events(&g);
    for (int i = 0; i < 60 && !g.obstacles[1].knocked; i++) step(&g, NONE);
    CHECK(g.obstacles[0].knocked && g.obstacles[1].knocked && !g.obstacles[2].knocked);
    CHECK(game_take_events(&g) & EVENT_KNOCK);
    CHECK(!game_wall_armed(&g, &g.obstacles[1]));
    float wall_x = g.obstacles[1].x;
    steps(&g, NONE, 6);
    CHECK(g.obstacles[1].x > wall_x && g.obstacles[1].y < wall_y && g.obstacles[1].angle != 0.0f);
    int  flying = 0;
    bool later = false;                                 /* 還在衝刺，後面的也會撞到 */
    while ((g.obstacles[0].active || g.obstacles[1].active || g.obstacles[2].active) && flying++ < 180) {
        step(&g, NONE);
        later = later || g.obstacles[2].knocked;
    }
    CHECK(later);
    CHECK(!g.obstacles[0].active && !g.obstacles[1].active && !g.obstacles[2].active);
    CHECK(g.phase == PHASE_PLAYING);

    /* 快結束時：落地範圍內的障礙變成金幣，範圍外的留著 */
    clear_world(&g);
    g.skill_time = 2.0f * TICK;
    g.speed = SPEED_MAX;                        /* 最快時範圍會超出畫面 */
    float safe = g.speed * (sqrtf(2.0f * DASH_HEIGHT / GRAVITY) + DASH_SAFE_SECONDS);
    g.obstacles[0] = ground_block(PLAYER_X + 200.0f);
    g.obstacles[1] = make_wall(PLAYER_X + safe - 100.0f);
    g.obstacles[2] = ground_block(PLAYER_X + safe + 300.0f);
    g.spawn_distance = 100.0f;                  /* 原本很快就要生成 */
    steps(&g, NONE, 2);
    CHECK(!game_dashing(&g) && !game_skill_active(&g));
    CHECK(g.obstacles[0].shattered && g.obstacles[1].shattered && game_obstacle_solid(&g.obstacles[2]));
    CHECK(LOGIC_WIDTH + g.spawn_distance >= PLAYER_X + safe);       /* 之後生成的也在範圍外 */
    CHECK(!any_obstacle_between(&g, PLAYER_X, PLAYER_X + safe - 2.0f * g.speed * TICK));

    /* 落下並且活著撐過 DASH_SAFE_SECONDS，期間可以操作 */
    int ticks = 0;
    while (!g.player.on_ground && ticks++ < 120) step(&g, NONE);
    CHECK(g.player.on_ground && g.player.y == GROUND_Y);
    g.obstacles[5] = ground_block(PLAYER_X + 5.0f);     /* 還在飛的撞飛障礙不會撞到人 */
    g.obstacles[5].knocked = true;
    step(&g, NONE);
    CHECK(g.phase == PHASE_PLAYING);
    g.obstacles[5].active = false;
    steps(&g, NONE, (int)(DASH_SAFE_SECONDS / TICK) - 3);
    CHECK(g.phase == PHASE_PLAYING);
    game_take_events(&g);
    step(&g, JUMP);
    CHECK(game_take_events(&g) & EVENT_JUMP);

    /* 結束在上層道路上方：落在路面上 */
    float top = GROUND_Y - ROAD_HEIGHT;
    g = skill_run(2, CHARACTER_C);
    clear_world(&g);
    g.skill_energy = 1.0f;
    steps(&g, NONE, 30);
    g.roads[0] = (Road){ true, 0.0f, top, 3000.0f };
    g.skill_time = TICK;
    for (int i = 0; i < 90; i++) {
        step(&g, NONE);
        CHECK(!inside_road(&g));
    }
    CHECK(g.player.on_ground && g.player.y == top && g.phase == PHASE_PLAYING);

    /* 結束在洞的上方：穿過洞掉到地面，不會卡在路裡 */
    g = skill_run(3, CHARACTER_C);
    clear_world(&g);
    g.skill_energy = 1.0f;
    steps(&g, NONE, 30);
    g.roads[0] = (Road){ true, 0.0f, top, PLAYER_X - 10.0f };
    g.roads[1] = (Road){ true, PLAYER_X + PLAYER_STAND_W + 140.0f, top, 2000.0f };
    g.skill_time = TICK;
    bool clean = true;
    for (int i = 0; i < 90; i++) {
        step(&g, NONE);
        clean = clean && !inside_road(&g);
    }
    CHECK(clean && g.phase == PHASE_PLAYING && g.player.on_ground);

    /* 從上層道路底下發動：穿過路面飛上去 */
    g = skill_run(4, CHARACTER_C);
    clear_world(&g);
    g.roads[0] = (Road){ true, 0.0f, top, 5000.0f };
    g.skill_energy = 1.0f;
    steps(&g, NONE, 30);
    CHECK(g.player.y == dash_y && g.phase == PHASE_PLAYING);
}

/* ---------- 自動玩家：能一直活著，代表每組障礙都躲得過 ---------- */

typedef enum { ROUTE_LOWER, ROUTE_UPPER, ROUTE_MIXED, ROUTE_COUNT } Route;

static GameInput bot(const GameState *g, Route route)
{
    GameInput in = {0};
    for (int i = 0; i < MAX_OBSTACLES; i++) {     /* 牆一出現就按，空中也可以 */
        if (game_wall_armed(g, &g->obstacles[i])) in.wall_pressed = true;
    }
    if (!g->player.on_ground) return in;

    /* 想走上層時，在入口附近起跳 */
    for (int i = 0; i < MAX_ROADS; i++) {
        const Road *r = &g->roads[i];
        if (!r->active || g->player.y != GROUND_Y) continue;
        bool want = route == ROUTE_UPPER || (route == ROUTE_MIXED && (int)r->w % 2 == 0);
        float seconds = (r->x - PLAYER_X) / g->speed;
        if (want && seconds < 0.3f && seconds > 0.0f) {
            in.jump_pressed = true;
            return in;
        }
    }

    /* 在上層遇到洞：跳過去，或（隨機路線）有時直接掉下去 */
    for (int i = 0; i < MAX_ROADS; i++) {
        const Road *r = &g->roads[i];
        if (!r->active || g->player.y != r->y || r->x > PLAYER_X + PLAYER_STAND_W || r->x + r->w <= PLAYER_X) continue;
        bool near_edge = (r->x + r->w - PLAYER_X) / g->speed < 0.1f;
        if (near_edge && (route == ROUTE_UPPER || (int)r->w % 2 == 0)) {
            in.jump_pressed = true;
            return in;
        }
    }

    const Obstacle *next = NULL;
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        const Obstacle *o = &g->obstacles[i];
        if (o->active && o->type != OBSTACLE_WALL && o->floor_y == g->player.y && o->x + o->w > PLAYER_X &&
            (!next || o->x < next->x)) next = o;
    }
    if (!next) return in;

    float bottom = next->floor_y - (next->y + next->h);
    if (bottom >= BAR_BOTTOM) {
        in.duck_held = next->x < PLAYER_X + 150.0f;
        return in;
    }
    /* 讓最高點落在障礙正上方 */
    float distance = next->x + next->w / 2.0f - (PLAYER_X + PLAYER_STAND_W / 2.0f);
    float lead = next->type == OBSTACLE_SPIKE ? 0.14f : JUMP_SPEED / GRAVITY;   /* 尖刺要頂著頭跳，滯空較短 */
    in.jump_pressed = distance <= g->speed * lead;
    return in;
}

static void test_bot_survives(void)
{
    static const char *names[ROUTE_COUNT] = { "lower", "upper", "mixed" };

    for (Route route = 0; route < ROUTE_COUNT; route++) {
        int deaths = 0, coins = 0, upper_ticks = 0, ticks = 0, shield_hits = 0, items = 0, picked = 0;
        for (uint32_t seed = 1; seed <= 100; seed++) {
            GameState g = new_run(seed);
            float next_item = g.next_item_distance;
            for (int i = 0; i < 60 * 180 && g.phase == PHASE_PLAYING; i++) {
                step(&g, bot(&g, route));
                ticks++;
                if (g.player.on_ground && g.player.y != GROUND_Y) upper_ticks++;
                unsigned events = game_take_events(&g);
                if (events & EVENT_SHIELD) shield_hits++;       /* 撞到了，只是被護盾擋下 */
                if (events & EVENT_ITEM) picked++;
                if (g.next_item_distance != next_item) items++;     /* 剛放了一個道具 */
                next_item = g.next_item_distance;
            }
            for (int n = 0; n < MAX_ITEMS; n++) items -= g.items[n].active;    /* 還沒到玩家面前的不算 */
            if (g.phase != PHASE_PLAYING) {
                deaths++;
                printf("bot died: %s route, seed %u at %d m, speed %.0f\n",
                       names[route], (unsigned)seed, g.score, g.speed);
            }
            coins += g.run_coins;
        }
        CHECK(deaths == 0);
        CHECK(shield_hits == 0);
        CHECK(picked >= items * 9 / 10);        /* 道具放在一般地面，照常跑就撿得到 */
        printf("bot %s: picked %d of %d items\n", names[route], picked, items);
        CHECK((upper_ticks > 0) == (route != ROUTE_LOWER));
        printf("bot %s: 100 runs of 180 s, %d deaths, %.0f coins per minute, %.0f%% of time on upper road\n",
               names[route], deaths, (float)coins / ((float)ticks * TICK / 60.0f), 100.0f * (float)upper_ticks / (float)ticks);
    }
}

/* 選用 B、C：技能自動發動，結束後照常躲得過，不會因為技能而死 */
static void test_bot_with_skills(void)
{
    static const char *names[CHARACTER_COUNT] = { "A", "B", "C" };

    for (CharacterId who = CHARACTER_B; who <= CHARACTER_C; who++) {
        int deaths = 0, casts = 0, shield_hits = 0, coins = 0, ticks = 0, meters = 0;
        float charged = 0.0f;       /* 技能沒發動時跑的距離，px；技能期間不累積能量 */
        for (uint32_t seed = 1; seed <= 40; seed++) {
            GameState g = skill_run(seed, who);
            for (int i = 0; i < 60 * 180 && g.phase == PHASE_PLAYING; i++) {
                bool active = game_skill_active(&g);
                float before = g.distance;
                step(&g, bot(&g, (Route)(seed % ROUTE_COUNT)));
                if (!active) charged += g.distance - before;
                ticks++;
                unsigned events = game_take_events(&g);
                if (events & EVENT_SKILL) casts++;
                if (events & EVENT_SHIELD) shield_hits++;
            }
            if (g.phase != PHASE_PLAYING) {
                deaths++;
                printf("bot with %s died: seed %u at %d m, skill %.2f s, energy %.2f\n",
                       names[who], (unsigned)seed, g.score, g.skill_time, g.skill_energy);
            }
            coins += g.run_coins;
            meters += g.score;
        }
        CHECK(deaths == 0);
        CHECK(shield_hits == 0);
        CHECK(casts >= (int)(charged / (SKILL_ENERGY_METERS * PX_PER_METER)) - 40);    /* 每局最後一段沒集滿 */
        printf("bot with %s: 40 runs of 180 s, %d deaths, %d skills, %.0f m per run, %.0f coins per minute\n",
               names[who], deaths, casts, (float)meters / 40.0f, (float)coins / ((float)ticks * TICK / 60.0f));
    }
}

/* ---------- 存檔 ---------- */

#define SAVE_TEST_FILE "build/test_save.txt"

static void write_text(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    fputs(text, f);
    fclose(f);
}

static bool file_exists(const char *path)
{
    FILE *f = fopen(path, "r");
    if (f) fclose(f);
    return f != NULL;
}

/* 寫入再讀回來相同，不留下暫存檔；覆蓋舊檔也可以 */
static void test_save_round_trip(void)
{
    Progress p = {
        .high_score = 2345, .coins = 678,
        .characters_unlocked = (1u << CHARACTER_A) | (1u << CHARACTER_C), .character_selected = CHARACTER_C,
        .accessories_unlocked = (1u << ACCESSORY_RED) | (1u << ACCESSORY_BLACK), .accessory_selected = ACCESSORY_BLACK,
    };
    remove(SAVE_TEST_FILE);
    CHECK(save_store(SAVE_TEST_FILE, &p));
    Progress back;
    CHECK(save_load(SAVE_TEST_FILE, &back) && save_same(&p, &back));
    CHECK(!file_exists(SAVE_TEST_FILE ".tmp"));

    p.coins = 1;
    p.accessory_selected = ACCESSORY_NONE;
    CHECK(save_store(SAVE_TEST_FILE, &p));
    CHECK(save_load(SAVE_TEST_FILE, &back) && save_same(&p, &back));

    Progress fresh = game_new_progress();
    CHECK(save_store(SAVE_TEST_FILE, &fresh));
    CHECK(save_load(SAVE_TEST_FILE, &back) && save_same(&fresh, &back));
    remove(SAVE_TEST_FILE);
}

/* 沒有存檔或檔案壞掉時，用全新的進度 */
static void test_save_missing_or_broken(void)
{
    Progress fresh = game_new_progress(), p;
    remove(SAVE_TEST_FILE);
    p.coins = 99;
    CHECK(!save_load(SAVE_TEST_FILE, &p) && save_same(&p, &fresh));

    const char *broken[] = { "", "hello\ncoins 50\n", "RUNNER_SAVE x\ncoins 50\n", "coins 50\nRUNNER_SAVE 1\n" };
    for (int i = 0; i < 4; i++) {
        write_text(SAVE_TEST_FILE, broken[i]);
        p.coins = 99;
        CHECK(!save_load(SAVE_TEST_FILE, &p) && save_same(&p, &fresh));
    }

    /* 讀不懂的行略過，缺少的值用預設值，太大的數字不採用 */
    write_text(SAVE_TEST_FILE, "RUNNER_SAVE 1\ncoins 40\ngarbage\nfuture_field 3\nhigh_score\n"
                               "high_score 99999999999\n\n");
    CHECK(save_load(SAVE_TEST_FILE, &p));
    CHECK(p.coins == 40 && p.high_score == 0 && p.characters_unlocked == fresh.characters_unlocked &&
          p.character_selected == CHARACTER_A && p.accessory_selected == ACCESSORY_NONE);

    /* 之後的版本多了欄位，這一版仍讀得到認得的值 */
    write_text(SAVE_TEST_FILE, "RUNNER_SAVE 7\nhigh_score 800\nnew_thing 5\n");
    CHECK(save_load(SAVE_TEST_FILE, &p) && p.high_score == 800);
    remove(SAVE_TEST_FILE);
}

/* 不合理的值會被修正 */
static void test_save_fix(void)
{
    write_text(SAVE_TEST_FILE, "RUNNER_SAVE 1\nhigh_score -5\ncoins -20\ncharacters_unlocked 252\n"
                               "character_selected 1\naccessories_unlocked -1\naccessory_selected 9\n");
    Progress p;
    CHECK(save_load(SAVE_TEST_FILE, &p));
    CHECK(p.high_score == 0 && p.coins == 0);
    CHECK(p.characters_unlocked == ((1u << CHARACTER_A) | (1u << CHARACTER_C)));     /* 252 只留下 C，再補上 A */
    CHECK(p.character_selected == CHARACTER_A);                                       /* B 沒解鎖，不能選用 */
    CHECK(p.accessories_unlocked == (1u << ACCESSORY_COUNT) - 1u);
    CHECK(p.accessory_selected == ACCESSORY_NONE);
    remove(SAVE_TEST_FILE);

    p = (Progress){ .characters_unlocked = 1u << CHARACTER_B, .character_selected = (CharacterId)7,
                    .accessories_unlocked = 1u << ACCESSORY_PURPLE, .accessory_selected = ACCESSORY_RED };
    save_fix(&p);
    CHECK(p.characters_unlocked == ((1u << CHARACTER_A) | (1u << CHARACTER_B)) && p.character_selected == CHARACTER_A);
    CHECK(p.accessory_selected == ACCESSORY_NONE);
    p.accessory_selected = ACCESSORY_PURPLE;
    p.character_selected = CHARACTER_B;
    save_fix(&p);
    CHECK(p.accessory_selected == ACCESSORY_PURPLE && p.character_selected == CHARACTER_B);   /* 合理的不變 */
}

/* 操作說明頁：按一次重設鍵要確認，再按一次才重設；取消、離開都不會重設 */
static void test_reset_progress(void)
{
    static const GameInput RESET = { .reset_pressed = true };
    GameState g;
    game_init(&g, 1);
    Progress rich = { .high_score = 1600, .coins = 300,
                      .characters_unlocked = (1u << CHARACTER_COUNT) - 1u, .character_selected = CHARACTER_B,
                      .accessories_unlocked = 1u << ACCESSORY_YELLOW, .accessory_selected = ACCESSORY_YELLOW };
    g.progress = rich;
    Progress fresh = game_new_progress();

    step(&g, RESET);                            /* 主畫面按了沒用 */
    CHECK(g.phase == PHASE_MENU && save_same(&g.progress, &rich));

    g.menu_cursor = MENU_HELP;
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_HELP && !g.reset_armed);

    step(&g, RESET);
    CHECK(g.reset_armed && save_same(&g.progress, &rich));
    step(&g, BACK);                             /* ESC 取消，留在這頁 */
    CHECK(g.phase == PHASE_HELP && !g.reset_armed && save_same(&g.progress, &rich));
    step(&g, RESET);
    step(&g, CONFIRM);                          /* Enter 也是取消 */
    CHECK(g.phase == PHASE_HELP && !g.reset_armed && save_same(&g.progress, &rich));
    step(&g, NONE);
    CHECK(!g.reset_armed);

    step(&g, RESET);
    step(&g, NONE);
    step(&g, RESET);
    CHECK(save_same(&g.progress, &fresh) && !g.reset_armed && g.reset_notice > 0.0f);
    CHECK(game_take_events(&g) & EVENT_RESET);
    steps(&g, NONE, (int)(RESET_NOTICE_SECONDS / TICK) + 2);
    CHECK(g.reset_notice == 0.0f && g.phase == PHASE_HELP);

    /* 取消後離開，下次進來不會還在等確認 */
    g.progress = rich;
    step(&g, RESET);
    CHECK(g.reset_armed);
    step(&g, BACK);                             /* 先取消 */
    step(&g, BACK);                             /* 再回主畫面 */
    CHECK(g.phase == PHASE_MENU);
    g.reset_armed = true;                       /* 就算還留著，進入這頁時也會清掉 */
    step(&g, CONFIRM);
    CHECK(g.phase == PHASE_HELP && !g.reset_armed);
    step(&g, RESET);
    CHECK(save_same(&g.progress, &rich));
}

/* 遊戲中直接關閉也算一局結束；在選單關閉不影響進度 */
static void test_close_records_score(void)
{
    GameState g = new_run(1);
    clear_world(&g);
    steps(&g, NONE, 60 * 5);
    int score = g.score;
    CHECK(score > 0 && g.progress.high_score == 0);
    game_close(&g);
    CHECK(g.progress.high_score == score && g.phase == PHASE_MENU);

    g = new_run(2);
    clear_world(&g);
    steps(&g, NONE, 60 * 3);
    step(&g, PAUSE);
    CHECK(g.phase == PHASE_PAUSED);
    score = g.score;
    game_close(&g);
    CHECK(g.progress.high_score == score);

    Progress before = g.progress;
    game_close(&g);
    CHECK(save_same(&g.progress, &before) && g.phase == PHASE_MENU);
}

/* ---------- 設定檔 ---------- */

#define SETTINGS_TEST_FILE "build/test_settings.txt"

static bool settings_equal(const Settings *a, const Settings *b)
{
    return a->unlock_meters_b == b->unlock_meters_b && a->unlock_meters_c == b->unlock_meters_c &&
           a->skill_energy_meters == b->skill_energy_meters && a->wall_min_meters == b->wall_min_meters &&
           fabsf(a->wall_chance - b->wall_chance) < 1e-5f;
}

/* 預設值等於 config.h；寫出再讀回相同；沒有檔案時用預設值 */
static void test_settings_file(void)
{
    Settings d = game_default_settings(), s;
    CHECK(d.unlock_meters_b == UNLOCK_METERS_B && d.unlock_meters_c == UNLOCK_METERS_C &&
          d.skill_energy_meters == SKILL_ENERGY_METERS && d.wall_min_meters == WALL_MIN_METERS &&
          d.wall_chance == WALL_CHANCE);
    GameState g;
    game_init(&g, 1);
    CHECK(settings_equal(&g.settings, &d));

    remove(SETTINGS_TEST_FILE);
    s.unlock_meters_b = 5;
    CHECK(!settings_load(SETTINGS_TEST_FILE, &s) && settings_equal(&s, &d));

    CHECK(settings_store(SETTINGS_TEST_FILE, &d));
    CHECK(settings_load(SETTINGS_TEST_FILE, &s) && settings_equal(&s, &d));

    Settings custom = { .unlock_meters_b = 30, .unlock_meters_c = 2500, .skill_energy_meters = 120,
                        .wall_min_meters = 0, .wall_chance = 0.35f };
    CHECK(settings_store(SETTINGS_TEST_FILE, &custom));
    CHECK(settings_load(SETTINGS_TEST_FILE, &s) && settings_equal(&s, &custom));

    /* 說明、空行、讀不懂的行略過，缺少的用預設值；小數的距離四捨五入 */
    write_text(SETTINGS_TEST_FILE, "# comment unlock_meters_b 1\n\nunlock_meters_c 900.6\nwall_chance\nhello world\n"
                                   "skill_energy_meters abc\nwall_chance 0.5\n");
    CHECK(settings_load(SETTINGS_TEST_FILE, &s));
    CHECK(s.unlock_meters_b == UNLOCK_METERS_B && s.unlock_meters_c == 901 &&
          s.skill_energy_meters == SKILL_ENERGY_METERS && s.wall_min_meters == WALL_MIN_METERS && s.wall_chance == 0.5f);

    /* 超出範圍的改成最接近的合理值 */
    write_text(SETTINGS_TEST_FILE, "unlock_meters_b -10\nunlock_meters_c 1e30\nskill_energy_meters 3\n"
                                   "wall_min_meters -1\nwall_chance 7\n");
    CHECK(settings_load(SETTINGS_TEST_FILE, &s));
    CHECK(s.unlock_meters_b == 0 && s.unlock_meters_c == 100000 && s.skill_energy_meters == 50 &&
          s.wall_min_meters == 0 && s.wall_chance == 1.0f);
    write_text(SETTINGS_TEST_FILE, "wall_chance -0.2\nskill_energy_meters nan\n");
    CHECK(settings_load(SETTINGS_TEST_FILE, &s) && s.wall_chance == 0.0f && s.skill_energy_meters == SKILL_ENERGY_METERS);
    remove(SETTINGS_TEST_FILE);
}

/* 遊戲照設定檔的值：解鎖距離、技能距離、牆壁 */
static void test_settings_used(void)
{
    /* 解鎖距離 */
    GameState g;
    game_init(&g, 1);
    g.settings.unlock_meters_b = 40;
    g.settings.unlock_meters_c = 60;
    CHECK(shop_unlock_meters(&g, CHARACTER_B) == 40 && shop_unlock_meters(&g, CHARACTER_C) == 60);
    step(&g, CONFIRM);
    run_to(&g, 45);
    CHECK(g.new_unlocks == (1u << CHARACTER_B) && shop_can_unlock(&g, CHARACTER_B) && !shop_can_unlock(&g, CHARACTER_C));

    /* 技能距離 */
    for (CharacterId who = CHARACTER_B; who <= CHARACTER_C; who++) {
        game_init(&g, 1);
        g.settings.skill_energy_meters = 120;
        g.progress.characters_unlocked |= 1u << who;
        g.progress.character_selected = who;
        step(&g, CONFIRM);
        clear_world(&g);
        game_take_events(&g);
        float start = g.distance;
        while (!(game_take_events(&g) & EVENT_SKILL) && g.score < 1000) step(&g, NONE);
        CHECK(fabsf((g.distance - start) / PX_PER_METER - 120.0f) < 1.0f);
    }

    /* 牆壁：機率 0 就不出現；從 0 公尺起、機率 1 時很早就出現，自動玩家照樣躲得過 */
    int walls = 0, early = 0, deaths = 0;
    for (uint32_t seed = 1; seed <= 20; seed++) {
        game_init(&g, seed);
        g.settings.wall_chance = 0.0f;
        step(&g, CONFIRM);
        for (int i = 0; i < 60 * 120 && g.phase == PHASE_PLAYING; i++) {
            step(&g, bot(&g, (Route)(seed % ROUTE_COUNT)));
            for (int k = 0; k < MAX_OBSTACLES; k++) walls += g.obstacles[k].active && g.obstacles[k].type == OBSTACLE_WALL;
        }
        deaths += g.phase != PHASE_PLAYING;
    }
    CHECK(walls == 0 && deaths == 0);

    for (uint32_t seed = 1; seed <= 20; seed++) {
        game_init(&g, seed);
        g.settings.wall_min_meters = 0;
        g.settings.wall_chance = 1.0f;
        step(&g, CONFIRM);
        bool seen_early = false;
        for (int i = 0; i < 60 * 120 && g.phase == PHASE_PLAYING; i++) {
            step(&g, bot(&g, (Route)(seed % ROUTE_COUNT)));
            for (int k = 0; k < MAX_OBSTACLES; k++)
                if (g.obstacles[k].active && g.obstacles[k].type == OBSTACLE_WALL && g.score < 100) seen_early = true;
        }
        early += seen_early;
        if (g.phase != PHASE_PLAYING) {
            deaths++;
            printf("bot died with walls everywhere: seed %u at %d m\n", (unsigned)seed, g.score);
        }
    }
    CHECK(early == 20 && deaths == 0);
}

int main(void)
{
    test_init();
    test_take_events_clears();
    test_menu();
    test_new_run_resets_items();
    test_character_screen();
    test_start_key_does_not_jump();
    test_jump();
    test_jump_animation_timers();
    test_fast_fall();
    test_collision_edges();
    test_flyer_heights();
    test_road();
    test_road_entry_timing();
    test_actions();
    test_traps();
    test_wall();
    test_item_spawn();
    test_magnet();
    test_magnet_paves_ground();
    test_magnet_spawns();
    test_shield();
    test_unlock_characters();
    test_accessory_shop();
    test_skill_energy();
    test_skill_b();
    test_skill_c();
    test_duck_run_gap();
    test_road_holes();
    test_never_inside_road();
    test_coins();
    test_score_and_speed();
    test_pause();
    test_restart();
    test_same_seed_same_run();
    test_spawn_rules();
    test_bot_survives();
    test_bot_with_skills();
    test_save_round_trip();
    test_save_missing_or_broken();
    test_save_fix();
    test_reset_progress();
    test_close_records_score();
    test_settings_file();
    test_settings_used();

    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
