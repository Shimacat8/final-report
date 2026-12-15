#include "game.h"

#include "shop.h"

/* ---------- 亂數（xorshift32） ---------- */

static uint32_t rng_next(GameState *g)
{
    uint32_t x = g->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng = x;
    return x;
}

/* 0（含）到 1（不含） */
static float rng_float(GameState *g)
{
    return (float)(rng_next(g) >> 8) / 16777216.0f;
}

/* min 到 max，兩端都含 */
static int rng_range(GameState *g, int min, int max)
{
    return min + (int)(rng_next(g) % (uint32_t)(max - min + 1));
}

/* ---------- 畫面切換 ---------- */

static void set_phase(GameState *g, GamePhase phase)
{
    g->phase = phase;
    g->phase_time = 0.0f;
}

static void start_run(GameState *g)
{
    g->player = (Player){ .y = GROUND_Y, .on_ground = true };
    for (int i = 0; i < MAX_OBSTACLES; i++) g->obstacles[i].active = false;
    for (int i = 0; i < MAX_COINS; i++) g->coins[i].active = false;
    g->speed = SPEED_START;
    g->distance = 0.0f;
    g->score = 0;
    g->run_coins = 0;
    g->new_record = false;
    g->spawn_distance = FIRST_SPAWN_DISTANCE;
    g->shield_ready = false;
    g->invincible_time = 0.0f;
    set_phase(g, PHASE_PLAYING);
}

static void record_score(GameState *g)
{
    if (g->score > g->progress.high_score) {
        g->progress.high_score = g->score;
        g->new_record = true;
    }
}

/* ---------- 碰撞 ---------- */

static bool overlaps(Box a, Box b)
{
    return a.x < b.x + b.w && b.x < a.x + a.w &&
           a.y < b.y + b.h && b.y < a.y + a.h;
}

Box game_player_box(const GameState *g)
{
    float w = g->player.ducking ? PLAYER_DUCK_W : PLAYER_STAND_W;
    float h = g->player.ducking ? PLAYER_DUCK_H : PLAYER_STAND_H;
    return (Box){ PLAYER_X, g->player.y - h, w, h };
}

static bool hits_obstacle(const GameState *g)
{
    Box p = game_player_box(g);
    p.x += HITBOX_INSET;
    p.y += HITBOX_INSET;
    p.w -= 2.0f * HITBOX_INSET;
    p.h -= 2.0f * HITBOX_INSET;

    for (int i = 0; i < MAX_OBSTACLES; i++) {
        const Obstacle *o = &g->obstacles[i];
        if (o->active && overlaps(p, (Box){ o->x, o->y, o->w, o->h })) return true;
    }
    return false;
}

static void collect_coins(GameState *g)
{
    Box p = game_player_box(g);
    for (int i = 0; i < MAX_COINS; i++) {
        Coin *c = &g->coins[i];
        Box box = { c->x - COIN_RADIUS, c->y - COIN_RADIUS, 2 * COIN_RADIUS, 2 * COIN_RADIUS };
        if (c->active && overlaps(p, box)) {
            c->active = false;
            g->run_coins++;
            g->progress.coins++;
            g->events |= EVENT_COIN;
        }
    }
}

/* ---------- 生成 ---------- */

static Obstacle make_obstacle(GameState *g, float x)
{
    Obstacle o = { .active = true, .count = 1, .x = x };

    if (g->score >= FLYING_MIN_METERS && rng_float(g) < FLYING_CHANCE) {
        static const float heights[] = { FLYING_LOW, FLYING_MID, FLYING_HIGH };
        o.type = OBSTACLE_FLYING;
        o.w = FLYING_W;
        o.h = FLYING_H;
        o.y = GROUND_Y - heights[rng_range(g, 0, 2)] - FLYING_H;
    } else if (rng_range(g, 0, 1) == 0) {
        o.type = OBSTACLE_SMALL;
        o.count = rng_range(g, 1, 3);
        o.w = SMALL_W * (float)o.count;
        o.h = SMALL_H;
        o.y = GROUND_Y - SMALL_H;
    } else {
        o.type = OBSTACLE_LARGE;
        o.count = rng_range(g, 1, g->speed > LARGE_TRIPLE_MIN_SPEED ? 3 : 2);
        o.w = LARGE_W * (float)o.count;
        o.h = LARGE_H;
        o.y = GROUND_Y - LARGE_H;
    }
    return o;
}

static void add_coin(GameState *g, float x, float y)
{
    for (int i = 0; i < MAX_COINS; i++) {
        if (!g->coins[i].active) {
            g->coins[i] = (Coin){ true, x, y };
            return;
        }
    }
}

/* 在障礙上方排成跳躍弧線，或在障礙後方的空地排成一列。 */
static void spawn_coins(GameState *g, const Obstacle *o, float gap)
{
    if (rng_float(g) >= COIN_GROUP_CHANCE) return;

    int  count = rng_range(g, COIN_GROUP_MIN, COIN_GROUP_MAX);
    bool arc = o->type != OBSTACLE_FLYING && rng_float(g) < COIN_ARC_CHANCE;
    float center = arc ? o->x + o->w / 2.0f : o->x + o->w + gap / 2.0f;
    float body_y = GROUND_Y - PLAYER_STAND_H / 2.0f;

    for (int i = 0; i < count; i++) {
        float offset = ((float)i - (float)(count - 1) / 2.0f) * COIN_SPACING;
        float y = body_y;
        if (arc) {
            /* 玩家在障礙正上方到達最高點時，身體中心經過的路徑 */
            float t = offset / g->speed;
            y -= JUMP_SPEED * JUMP_SPEED / (2.0f * GRAVITY) - 0.5f * GRAVITY * t * t;
        }
        add_coin(g, center + offset, y);
    }
}

static void spawn(GameState *g, float x)
{
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (g->obstacles[i].active) continue;

        Obstacle o = make_obstacle(g, x);
        float gap = g->speed * GAP_SECONDS * (1.0f + rng_float(g) * (GAP_RANDOM_MAX - 1.0f));
        g->obstacles[i] = o;
        g->spawn_distance += o.w + gap;
        spawn_coins(g, &o, gap);
        return;
    }
}

/* ---------- 遊戲中 ---------- */

static void update_player(GameState *g, const GameInput *in, float dt)
{
    Player *p = &g->player;

    if (p->on_ground && in->jump_pressed) {
        p->vy = -JUMP_SPEED;
        p->on_ground = false;
        g->events |= EVENT_JUMP;
    }

    if (!p->on_ground) {
        if (in->duck_held && p->vy < FAST_FALL_SPEED) p->vy = FAST_FALL_SPEED;
        p->y += p->vy * dt + 0.5f * GRAVITY * dt * dt;
        p->vy += GRAVITY * dt;
        if (p->y >= GROUND_Y) {
            p->y = GROUND_Y;
            p->vy = 0.0f;
            p->on_ground = true;
            g->events |= EVENT_LAND;
        }
    }

    p->ducking = p->on_ground && in->duck_held;
}

static void update_world(GameState *g, float dt)
{
    g->speed += SPEED_GAIN * dt;
    if (g->speed > SPEED_MAX) g->speed = SPEED_MAX;

    float dx = g->speed * dt;
    g->distance += dx;

    int old_score = g->score;
    g->score = (int)(g->distance / PX_PER_METER);
    if (g->score / MILESTONE_METERS > old_score / MILESTONE_METERS) g->events |= EVENT_MILESTONE;

    for (int i = 0; i < MAX_OBSTACLES; i++) {
        Obstacle *o = &g->obstacles[i];
        o->x -= dx;
        if (o->x + o->w < 0.0f) o->active = false;
    }
    for (int i = 0; i < MAX_COINS; i++) {
        Coin *c = &g->coins[i];
        c->x -= dx;
        if (c->x + COIN_RADIUS < 0.0f) c->active = false;
    }

    g->spawn_distance -= dx;
    if (g->spawn_distance <= 0.0f) spawn(g, LOGIC_WIDTH + g->spawn_distance);
}

static void update_playing(GameState *g, const GameInput *in, float dt)
{
    if (in->pause_pressed || in->back_pressed) {
        set_phase(g, PHASE_PAUSED);
        return;
    }

    update_player(g, in, dt);
    update_world(g, dt);
    collect_coins(g);

    if (g->invincible_time > 0.0f) {
        g->invincible_time -= dt;
    } else if (hits_obstacle(g)) {
        record_score(g);
        g->events |= EVENT_DEATH;
        set_phase(g, PHASE_GAME_OVER);
    }
}

/* ---------- 其他畫面 ---------- */

static void update_menu(GameState *g, const GameInput *in)
{
    if (in->menu_up_pressed) g->menu_cursor = (g->menu_cursor + MENU_COUNT - 1) % MENU_COUNT;
    if (in->menu_down_pressed) g->menu_cursor = (g->menu_cursor + 1) % MENU_COUNT;
    if (!in->confirm_pressed) return;

    switch ((MenuItem)g->menu_cursor) {
    case MENU_START:     start_run(g); break;
    case MENU_CHARACTER: set_phase(g, PHASE_CHARACTER); break;
    case MENU_SHOP:      set_phase(g, PHASE_SHOP); break;
    case MENU_QUIT:      g->quit_requested = true; break;
    case MENU_COUNT:     break;
    }
}

static void update_paused(GameState *g, const GameInput *in)
{
    if (in->back_pressed) {
        record_score(g);
        set_phase(g, PHASE_MENU);
    } else if (in->pause_pressed || in->confirm_pressed) {
        set_phase(g, PHASE_PLAYING);
    }
}

static void update_game_over(GameState *g, const GameInput *in)
{
    /* 避免死亡瞬間還在按跳躍而直接重開 */
    if (g->phase_time < RESTART_DELAY) return;

    if (in->back_pressed) set_phase(g, PHASE_MENU);
    else if (in->jump_pressed || in->confirm_pressed) start_run(g);
}

/* ---------- 對外函式 ---------- */

void game_init(GameState *g, uint32_t seed)
{
    *g = (GameState){0};
    g->phase = PHASE_MENU;
    g->player.y = GROUND_Y;
    g->player.on_ground = true;
    g->speed = SPEED_START;
    g->progress.characters_unlocked = 1u << CHARACTER_A;
    g->rng = seed != 0 ? seed : 1;  /* xorshift 的狀態不能是 0 */
}

void game_update(GameState *g, const GameInput *in, float dt)
{
    g->phase_time += dt;

    switch (g->phase) {
    case PHASE_MENU:      update_menu(g, in); break;
    case PHASE_PLAYING:   update_playing(g, in, dt); break;
    case PHASE_PAUSED:    update_paused(g, in); break;
    case PHASE_GAME_OVER: update_game_over(g, in); break;
    case PHASE_SHOP:
        if (in->back_pressed) set_phase(g, PHASE_MENU);
        else shop_update(g, in);
        break;
    case PHASE_CHARACTER:
        /* TODO(M2)：選用與解鎖角色 */
        if (in->back_pressed) set_phase(g, PHASE_MENU);
        break;
    }
}

unsigned game_take_events(GameState *g)
{
    unsigned events = g->events;
    g->events = 0;
    return events;
}
