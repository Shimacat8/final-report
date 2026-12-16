#include "game.h"

#include <stddef.h>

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
    for (int i = 0; i < MAX_ROADS; i++) g->roads[i].active = false;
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

/* 生成點再往後 px 的位置到達玩家時，速度會比現在快多少也算進去。 */
static float speed_after(const GameState *g, float px)
{
    float speed = g->speed + SPEED_GAIN * px / g->speed;
    return speed < SPEED_MAX ? speed : SPEED_MAX;
}

static float random_gap(GameState *g, float speed)
{
    return speed * GAP_SECONDS * (1.0f + rng_float(g) * (GAP_RANDOM_MAX - 1.0f));
}

static Obstacle make_obstacle(GameState *g, float x, float floor_y, float speed)
{
    Obstacle o = { .active = true, .count = 1, .x = x, .floor_y = floor_y };

    if (g->score >= FLYING_MIN_METERS && rng_float(g) < FLYING_CHANCE) {
        static const float heights[] = { FLYING_LOW, FLYING_MID, FLYING_HIGH };
        o.type = OBSTACLE_FLYING;
        o.w = FLYING_W;
        o.h = FLYING_H;
        o.y = floor_y - heights[rng_range(g, 0, 2)] - FLYING_H;
    } else if (rng_range(g, 0, 1) == 0) {
        o.type = OBSTACLE_SMALL;
        o.count = rng_range(g, 1, 3);
        o.w = SMALL_W * (float)o.count;
        o.h = SMALL_H;
        o.y = floor_y - SMALL_H;
    } else {
        o.type = OBSTACLE_LARGE;
        o.count = rng_range(g, 1, speed > LARGE_TRIPLE_MIN_SPEED ? 3 : 2);
        o.w = LARGE_W * (float)o.count;
        o.h = LARGE_H;
        o.y = floor_y - LARGE_H;
    }
    return o;
}

/* 從道路底面垂下來，只能蹲下通過。 */
static Obstacle make_hanging(float x)
{
    float top = GROUND_Y - ROAD_HEIGHT + ROAD_THICKNESS;
    return (Obstacle){
        .active = true, .type = OBSTACLE_HANGING, .count = 1,
        .x = x, .y = top, .w = HANGING_W, .h = GROUND_Y - FLYING_MID - top,
        .floor_y = GROUND_Y,
    };
}

static void add_obstacle(GameState *g, const Obstacle *o)
{
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (!g->obstacles[i].active) {
            g->obstacles[i] = *o;
            return;
        }
    }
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

/* 起跳 t 秒後離起跳路面的高度 */
static float jump_height(float t)
{
    return JUMP_SPEED * t - 0.5f * GRAVITY * t * t;
}

/* 在障礙上方排成跳躍弧線，或在障礙後方的空地排成一列。 */
static void spawn_coins(GameState *g, const Obstacle *o, float gap, float speed, float chance)
{
    if (rng_float(g) >= chance) return;

    int  count = rng_range(g, COIN_GROUP_MIN, COIN_GROUP_MAX);
    bool on_floor = o->type == OBSTACLE_SMALL || o->type == OBSTACLE_LARGE;
    bool arc = on_floor && rng_float(g) < COIN_ARC_CHANCE;
    float center = arc ? o->x + o->w / 2.0f : o->x + o->w + gap / 2.0f;
    float body_y = o->floor_y - PLAYER_STAND_H / 2.0f;

    for (int i = 0; i < count; i++) {
        float offset = ((float)i - (float)(count - 1) / 2.0f) * COIN_SPACING;
        /* 玩家在障礙正上方到達最高點時，身體中心經過的路徑 */
        float y = arc ? body_y - jump_height(JUMP_SPEED / GRAVITY + offset / speed) : body_y;
        add_coin(g, center + offset, y);
    }
}

static void spawn_single(GameState *g, float x)
{
    Obstacle o = make_obstacle(g, x, GROUND_Y, g->speed);
    float gap = random_gap(g, g->speed);
    add_obstacle(g, &o);
    spawn_coins(g, &o, gap, g->speed, COIN_GROUP_CHANCE);
    g->spawn_distance += o.w + gap;
}

/* 一次生成整段道路，以及上下兩層的障礙與金幣。 */
static void spawn_road(GameState *g, Road *road, float x)
{
    float top = GROUND_Y - ROAD_HEIGHT;

    /* 金幣：只有上層、只有下層、兩層都有，機率相同 */
    int   reward = rng_range(g, 0, 2);
    float upper_chance = reward != 1 ? 1.0f : 0.0f;
    float lower_chance = reward != 0 ? 1.0f : 0.0f;

    /* 上層 */
    float length = g->speed * ROAD_ENTRY_SECONDS;
    for (int n = rng_range(g, ROAD_OBSTACLES_MIN, ROAD_OBSTACLES_MAX); n > 0; n--) {
        float speed = speed_after(g, length);
        Obstacle o = make_obstacle(g, x + length, top, speed);
        float gap = random_gap(g, speed);
        add_obstacle(g, &o);
        spawn_coins(g, &o, gap, speed, upper_chance);
        length += o.w + gap;
    }
    *road = (Road){ true, x, top, length };

    /* 下層：最後一個要離出口夠遠 */
    float at = random_gap(g, g->speed);
    while (at + HANGING_W + speed_after(g, at) * GAP_SECONDS < length) {
        float speed = speed_after(g, at);
        Obstacle o = make_hanging(x + at);
        float gap = random_gap(g, speed);
        add_obstacle(g, &o);
        if (at + o.w + gap < length) spawn_coins(g, &o, gap, speed, lower_chance);
        at += o.w + gap;
    }

    g->spawn_distance += length + speed_after(g, length) * ROAD_EXIT_SECONDS;
}

static void spawn(GameState *g, float x)
{
    if (g->score >= ROAD_MIN_METERS && rng_float(g) < ROAD_CHANCE) {
        for (int i = 0; i < MAX_ROADS; i++) {
            if (!g->roads[i].active) {
                spawn_road(g, &g->roads[i], x);
                return;
            }
        }
    }
    spawn_single(g, x);
}

/* ---------- 遊戲中 ---------- */

/* 玩家目前水平位置上的道路，沒有則回傳 NULL。道路之間有間隔，最多只會有一段。 */
static const Road *road_at_player(const GameState *g)
{
    for (int i = 0; i < MAX_ROADS; i++) {
        const Road *r = &g->roads[i];
        if (r->active && r->x < PLAYER_X + PLAYER_STAND_W && r->x + r->w > PLAYER_X) return r;
    }
    return NULL;
}

/* 在下層時，頭頂碰到道路底部時的腳底 Y 座標 */
static float road_ceiling(const Road *r)
{
    return r->y + ROAD_THICKNESS + PLAYER_STAND_H;
}

static void land(GameState *g, float y)
{
    g->player.y = y;
    g->player.vy = 0.0f;
    g->player.on_ground = true;
    g->events |= EVENT_LAND;
}

/* 道路入口移到玩家身上時，若身體卡在路面的高度，就決定走上層或下層。 */
static void enter_road(GameState *g)
{
    Player *p = &g->player;
    const Road *r = road_at_player(g);
    if (!r || p->y <= r->y || p->y >= road_ceiling(r)) return;

    if (p->y <= GROUND_Y - ROAD_LEDGE) {
        land(g, r->y);
    } else {
        p->y = road_ceiling(r);
        if (p->vy < 0.0f) p->vy = 0.0f;
    }
}

static void update_player(GameState *g, const GameInput *in, float dt)
{
    Player *p = &g->player;
    const Road *road = road_at_player(g);

    if (p->on_ground && in->jump_pressed) {
        p->vy = -JUMP_SPEED;
        p->on_ground = false;
        g->events |= EVENT_JUMP;
    } else if (p->on_ground && p->y < GROUND_Y && !road) {
        p->on_ground = false;   /* 走到道路盡頭，開始落下 */
    }

    if (!p->on_ground) {
        float from_y = p->y;
        if (in->duck_held && p->vy < FAST_FALL_SPEED) p->vy = FAST_FALL_SPEED;
        p->y += p->vy * dt + 0.5f * GRAVITY * dt * dt;
        p->vy += GRAVITY * dt;
        if (road && from_y <= road->y && p->y >= road->y) {
            land(g, road->y);
        } else if (road && from_y >= road_ceiling(road) && p->y < road_ceiling(road)) {
            p->y = road_ceiling(road);  /* 頂到頭 */
            p->vy = 0.0f;
        } else if (p->y >= GROUND_Y) {
            land(g, GROUND_Y);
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
    for (int i = 0; i < MAX_ROADS; i++) {
        Road *r = &g->roads[i];
        r->x -= dx;
        if (r->x + r->w < 0.0f) r->active = false;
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
    enter_road(g);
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
