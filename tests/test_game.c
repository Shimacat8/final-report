/* 邏輯測試，不開視窗，也不連結 raylib。 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "game.h"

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
    CHECK(g.progress.item_selected == ITEM_NONE);
    CHECK(g.progress.characters_unlocked & (1u << g.progress.character_selected));
    CHECK(g.rng != 0);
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
    CHECK(g.phase == PHASE_MENU);

    step(&g, BACK);                             /* 主畫面按 ESC 不會離開 */
    CHECK(g.phase == PHASE_MENU && !g.quit_requested);

    step(&g, DOWN);
    step(&g, CONFIRM);
    CHECK(g.quit_requested);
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
    CHECK(survives_flyer(FLYING_HIGH, NONE));
}

static void test_coins(void)
{
    GameState g = new_run(1);
    clear_world(&g);
    g.coins[0] = (Coin){ true, PLAYER_X + 20, GROUND_Y - 20 };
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
    for (int i = 0; i < 60 * 120; i++) {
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

static const Obstacle *rightmost(const GameState *g)
{
    const Obstacle *best = NULL;
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        const Obstacle *o = &g->obstacles[i];
        if (o->active && (!best || o->x > best->x)) best = o;
    }
    return best;
}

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

static void test_spawn_rules(void)
{
    int spawned = 0, bad_gap = 0, bad_width = 0, bad_coin = 0, coins = 0, max_coins = 0;
    int by_type[3] = {0};

    for (uint32_t seed = 1; spawned < 10000; seed++) {
        GameState g = new_run(seed);
        g.invincible_time = 1e6f;
        Obstacle prev = { .x = -1e9f };
        float prev_speed = 0.0f;

        for (int i = 0; i < 60 * 120; i++) {
            float before = g.distance;
            step(&g, NONE);
            prev.x -= g.distance - before;

            const Obstacle *o = rightmost(&g);
            if (!o || o->x < prev.x + 1.0f) continue;

            float above = 2.0f * sqrtf(2.0f * (JUMP_SPEED * JUMP_SPEED / (2.0f * GRAVITY)
                                               - (GROUND_Y - o->y)) / GRAVITY);
            bool walk_under = o->type == OBSTACLE_FLYING && o->y + o->h <= GROUND_Y - FLYING_MID;
            if (!walk_under && o->w + PLAYER_STAND_W >= g.speed * above) bad_width++;
            /* 浮點誤差留 1 px */
            if (o->x - (prev.x + prev.w) < prev_speed * GAP_SECONDS - 1.0f) bad_gap++;
            if (coin_touches_obstacle(&g)) bad_coin++;

            int active = 0;
            for (int c = 0; c < MAX_COINS; c++) active += g.coins[c].active;
            if (active > max_coins) max_coins = active;

            by_type[o->type]++;
            prev = *o;
            prev_speed = g.speed;
            spawned++;
        }
        coins += g.run_coins;
    }
    CHECK(bad_gap == 0);
    CHECK(bad_width == 0);
    CHECK(bad_coin == 0);
    CHECK(max_coins < MAX_COINS);               /* 陣列夠大，不會漏生 */
    CHECK(by_type[0] > 0 && by_type[1] > 0 && by_type[2] > 0);
    CHECK(coins > 0);
    printf("spawn: %d obstacles (small %d, large %d, flying %d), at most %d coins at once\n",
           spawned, by_type[0], by_type[1], by_type[2], max_coins);
}

/* ---------- 自動玩家：能一直活著，代表每組障礙都躲得過 ---------- */

static GameInput bot(const GameState *g)
{
    GameInput in = {0};
    const Obstacle *next = NULL;
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        const Obstacle *o = &g->obstacles[i];
        if (o->active && o->x + o->w > PLAYER_X && (!next || o->x < next->x)) next = o;
    }
    if (!next) return in;

    float bottom = GROUND_Y - (next->y + next->h);
    if (next->type == OBSTACLE_FLYING && bottom >= FLYING_HIGH) return in;
    if (next->type == OBSTACLE_FLYING && bottom >= FLYING_MID) {
        in.duck_held = next->x < PLAYER_X + 150.0f;
        return in;
    }
    /* 讓最高點落在障礙正上方 */
    float distance = next->x + next->w / 2.0f - (PLAYER_X + PLAYER_STAND_W / 2.0f);
    in.jump_pressed = distance <= g->speed * JUMP_SPEED / GRAVITY;
    return in;
}

static void test_bot_survives(void)
{
    int deaths = 0, coins = 0;
    float seconds = 0.0f;
    for (uint32_t seed = 1; seed <= 100; seed++) {
        GameState g = new_run(seed);
        for (int i = 0; i < 60 * 180 && g.phase == PHASE_PLAYING; i++) {
            step(&g, bot(&g));
            seconds += TICK;
        }
        if (g.phase != PHASE_PLAYING) {
            deaths++;
            printf("bot died: seed %u at %d m, speed %.0f\n", (unsigned)seed, g.score, g.speed);
        }
        coins += g.run_coins;
    }
    CHECK(deaths == 0);
    printf("bot: 100 runs of 180 s, %d deaths, %.0f coins per minute\n",
           deaths, (float)coins / (seconds / 60.0f));
}

int main(void)
{
    test_init();
    test_take_events_clears();
    test_menu();
    test_start_key_does_not_jump();
    test_jump();
    test_fast_fall();
    test_collision_edges();
    test_flyer_heights();
    test_coins();
    test_score_and_speed();
    test_pause();
    test_restart();
    test_same_seed_same_run();
    test_spawn_rules();
    test_bot_survives();

    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
