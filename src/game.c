#include "game.h"

#include <math.h>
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

static Player new_player(void)
{
    return (Player){ .y = GROUND_Y, .on_ground = true,
                     .jump_time = PLAYER_ANIM_IDLE, .land_time = PLAYER_ANIM_IDLE };
}

static void start_run(GameState *g)
{
    g->player = new_player();
    for (int i = 0; i < MAX_OBSTACLES; i++) g->obstacles[i].active = false;
    for (int i = 0; i < MAX_ROADS; i++) g->roads[i].active = false;
    for (int i = 0; i < MAX_COINS; i++) g->coins[i].active = false;
    for (int i = 0; i < MAX_ITEMS; i++) g->items[i].active = false;
    g->speed = SPEED_START;
    g->distance = 0.0f;
    g->score = 0;
    g->run_coins = 0;
    g->new_record = false;
    g->new_unlocks = 0;
    g->spawn_distance = FIRST_SPAWN_DISTANCE;
    g->next_item_distance = ITEM_INTERVAL_METERS * PX_PER_METER;
    g->magnet_time = 0.0f;
    g->magnet_trail = 0.0f;
    g->shield_ready = false;
    g->shield_time = 0.0f;
    g->invincible_time = 0.0f;
    g->skill_energy = 0.0f;
    g->skill_time = 0.0f;
    set_phase(g, PHASE_PLAYING);
}

/* 一局結束時（撞到，或從暫停回主畫面）呼叫：更新最高分，記下可以去解鎖的角色 */
static void record_score(GameState *g)
{
    int old_best = g->progress.high_score;
    if (g->score > g->progress.high_score) {
        g->progress.high_score = g->score;
        g->new_record = true;
    }
    shop_note_unlockable(g, old_best);
}

/* ---------- 技能狀態 ---------- */

float game_skill_seconds(CharacterId id)
{
    switch (id) {
    case CHARACTER_B: return SKILL_B_SECONDS;
    case CHARACTER_C: return SKILL_C_SECONDS;
    default:          return 0.0f;
    }
}

bool game_skill_active(const GameState *g)
{
    return g->skill_time > 0.0f;
}

bool game_dashing(const GameState *g)
{
    return game_skill_active(g) && g->progress.character_selected == CHARACTER_C;
}

/* 道具的磁鐵，或 B、C 的技能 */
static bool magnet_on(const GameState *g)
{
    return g->magnet_time > 0.0f || game_skill_active(g);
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

Box game_obstacle_box(const Obstacle *o)
{
    float h = o->h * (1.0f - o->hidden);
    float y = o->type == OBSTACLE_TRAP_BELOW ? o->y + o->h - h : o->y;
    return (Box){ o->x, y, o->w, h };
}

bool game_obstacle_solid(const Obstacle *o)
{
    return o->active && !o->knocked && !o->shattered;
}

bool game_wall_armed(const GameState *g, const Obstacle *o)
{
    (void)g;
    return game_obstacle_solid(o) && o->type == OBSTACLE_WALL && o->x < LOGIC_WIDTH && o->x + o->w > PLAYER_X;
}

/* 按一次打破最近的一面牆；牆還沒出現在畫面上時按沒有效果。 */
static void break_wall(GameState *g, bool pressed)
{
    if (!pressed) return;

    Obstacle *wall = NULL;
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        Obstacle *o = &g->obstacles[i];
        if (game_wall_armed(g, o) && (!wall || o->x < wall->x)) wall = o;
    }
    if (wall) {
        wall->active = false;
        g->events |= EVENT_WALL_BREAK;
    }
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
        if (game_obstacle_solid(o) && o->hidden < 1.0f && overlaps(p, game_obstacle_box(o))) return true;
    }
    return false;
}

/* 磁鐵期間，玩家前方 MAGNET_RANGE 內（含後方）的金幣開始飛向玩家。
 * 已經起飛的金幣在磁鐵結束後也會繼續飛，直到被撿到。 */
static void pull_coins(GameState *g, float dt, bool magnet)
{
    Box   p = game_player_box(g);
    float px = p.x + p.w / 2.0f, py = p.y + p.h / 2.0f;
    for (int i = 0; i < MAX_COINS; i++) {
        Coin *c = &g->coins[i];
        if (!c->active) continue;
        if (magnet && c->x - px <= MAGNET_RANGE) c->pulled = true;
        if (!c->pulled) continue;
        float dx = px - c->x, dy = py - c->y;
        float length = sqrtf(dx * dx + dy * dy);
        float move = MAGNET_PULL_SPEED * dt;
        if (length <= move) {
            c->x = px;
            c->y = py;
        } else {
            c->x += dx / length * move;
            c->y += dy / length * move;
        }
    }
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

Box game_item_box(const Item *item)
{
    return (Box){ item->x - ITEM_SIZE / 2.0f, item->y - ITEM_SIZE / 2.0f, ITEM_SIZE, ITEM_SIZE };
}

static void collect_items(GameState *g)
{
    Box p = game_player_box(g);
    for (int i = 0; i < MAX_ITEMS; i++) {
        Item *item = &g->items[i];
        if (!item->active || !overlaps(p, game_item_box(item))) continue;
        item->active = false;
        g->events |= EVENT_ITEM;
        if (item->type == ITEM_MAGNET) g->magnet_time = MAGNET_SECONDS;    /* 重新計時 */
        else if (!g->shield_ready) {
            g->shield_ready = true;                                         /* 最多一層 */
            g->shield_time = SHIELD_POP_SECONDS;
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

/* 從 top 垂到離路面 FLYING_MID 的高度，只能蹲下通過。 */
static Obstacle make_hanging(float x, float floor_y, float top)
{
    return (Obstacle){
        .active = true, .type = OBSTACLE_HANGING, .count = 1,
        .x = x, .y = top, .w = HANGING_W, .h = floor_y - FLYING_MID - top,
        .floor_y = floor_y,
    };
}

static Obstacle make_spike(float x)
{
    return (Obstacle){
        .active = true, .type = OBSTACLE_SPIKE, .count = 1,
        .x = x, .y = GROUND_Y - SPIKE_H, .w = SPIKE_W, .h = SPIKE_H,
        .floor_y = GROUND_Y,
    };
}

static Obstacle make_bar(float x)
{
    return (Obstacle){
        .active = true, .type = OBSTACLE_BAR, .count = 1,
        .x = x, .y = GROUND_Y - BAR_BOTTOM - BAR_H, .w = BAR_W, .h = BAR_H,
        .floor_y = GROUND_Y,
    };
}

static Obstacle make_flying(float x, float floor_y, float bottom)
{
    return (Obstacle){
        .active = true, .type = OBSTACLE_FLYING, .count = 1,
        .x = x, .y = floor_y - bottom - FLYING_H, .w = FLYING_W, .h = FLYING_H,
        .floor_y = floor_y,
    };
}

static Obstacle make_block(float x, float floor_y, ObstacleType type, int count)
{
    float w = type == OBSTACLE_SMALL ? SMALL_W : LARGE_W;
    float h = type == OBSTACLE_SMALL ? SMALL_H : LARGE_H;
    return (Obstacle){
        .active = true, .type = type, .count = count,
        .x = x, .y = floor_y - h, .w = w * (float)count, .h = h,
        .floor_y = floor_y,
    };
}

typedef enum { ACTION_JUMP, ACTION_DUCK, ACTION_EITHER, ACTION_COUNT } Action;

/* 一般地面與上層的障礙 */
static Obstacle make_obstacle(GameState *g, float x, float floor_y, float speed)
{
    bool   variety = g->score >= VARIETY_MIN_METERS;
    Action action = variety ? (Action)rng_range(g, 0, ACTION_COUNT - 1) : ACTION_JUMP;

    if (action == ACTION_DUCK) return make_hanging(x, floor_y, 0.0f);
    if (action == ACTION_EITHER) return make_flying(x, floor_y, FLYING_MID);

    switch (rng_range(g, 0, variety ? 2 : 1)) {
    case 0:  return make_block(x, floor_y, OBSTACLE_SMALL, rng_range(g, 1, 3));
    case 1:  return make_block(x, floor_y, OBSTACLE_LARGE,
                               rng_range(g, 1, speed > LARGE_TRIPLE_MIN_SPEED ? 3 : 2));
    default: return make_flying(x, floor_y, FLYING_LOW);
    }
}

/* 道路下層的障礙 */
static Obstacle make_lower_obstacle(GameState *g, float x, bool allow_spike)
{
    switch ((Action)rng_range(g, allow_spike ? 0 : 1, ACTION_COUNT - 1)) {
    case ACTION_JUMP:   return make_spike(x);
    case ACTION_EITHER: return make_bar(x);
    default:            return make_hanging(x, GROUND_Y, GROUND_Y - ROAD_HEIGHT + ROAD_THICKNESS);
    }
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
            g->coins[i] = (Coin){ .active = true, .x = x, .y = y };
            return;
        }
    }
}

/* 障礙變成排滿它範圍的金幣（B 的技能、C 落地前清出空地）。藏著的陷阱也算。
 * 障礙本身炸成粒子散開，SHATTER_SECONDS 後才消失。 */
static void obstacle_to_coins(GameState *g, Obstacle *o)
{
    int cols = (int)(o->w / COIN_SPACING + 0.5f);
    int rows = (int)(o->h / COIN_SPACING + 0.5f);
    if (cols < 1) cols = 1;
    if (rows < 1) rows = 1;
    if (rows > 3) rows = 3;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            add_coin(g, o->x + o->w * ((float)c + 0.5f) / (float)cols,
                     o->y + o->h * ((float)r + 0.5f) / (float)rows);
        }
    }
    o->shattered = true;
    o->shatter_time = 0.0f;
    o->hidden = 0.0f;                               /* 藏著的陷阱整個炸出來 */
    g->events |= EVENT_SHATTER;
}

typedef struct {
    float w;            /* 整串總寬 */
    float step;         /* 相鄰兩個左端的距離 */
    int   count;
    bool  spaced;       /* 空隙型，中間可以站起來 */
} Run;

/* 加入障礙。只能蹲的會隨機連續出現 1 到 DUCK_RUN_MAX 個，總寬不超過 max_w。
 * 空隙型的中間要放金幣，所以 allow_coins 為 false 時只用緊密型。 */
static Run add_obstacle_run(GameState *g, const Obstacle *o, float speed, float max_w, bool allow_coins)
{
    Run run = { .w = o->w, .step = 0.0f, .count = 1 };

    if (o->type == OBSTACLE_HANGING || o->type == OBSTACLE_TRAP_ABOVE) {
        /* 從上方刺出的陷阱較常直接是最長的空隙型，站起來吃金幣 */
        bool long_spaced = o->type == OBSTACLE_TRAP_ABOVE && allow_coins && rng_float(g) < TRAP_ABOVE_SPACED_CHANCE;
        run.count = long_spaced ? DUCK_RUN_MAX : rng_range(g, 1, DUCK_RUN_MAX);
        run.spaced = long_spaced || (allow_coins && rng_float(g) < DUCK_RUN_SPACED_CHANCE);
        run.step = o->w + (run.spaced ? PLAYER_STAND_W + speed * DUCK_RUN_STAND_SECONDS
                                      : speed * DUCK_RUN_TIGHT_SECONDS);
        while (run.count > 1 && run.step * (float)(run.count - 1) + o->w > max_w) run.count--;
        run.w = run.step * (float)(run.count - 1) + o->w;
    }

    for (int i = 0; i < run.count; i++) {
        Obstacle next = *o;
        next.x += run.step * (float)i;
        add_obstacle(g, &next);

        /* 陷阱的金幣由 spawn_trap 排成連續的軌跡 */
        if (run.spaced && i > 0 && o->type == OBSTACLE_HANGING) {
            float center = next.x - (run.step - o->w) / 2.0f;
            add_coin(g, center - STAND_COIN_SPACING / 2.0f, o->floor_y - STAND_COIN_HEIGHT);
            add_coin(g, center + STAND_COIN_SPACING / 2.0f, o->floor_y - STAND_COIN_HEIGHT);
        }
    }
    return run;
}

/* 起跳 t 秒後離起跳路面的高度 */
static float jump_height(float t)
{
    return JUMP_SPEED * t - 0.5f * GRAVITY * t * t;
}

/* 在障礙（或洞）上方排成跳躍弧線，或在後方的空地排成一列。x、w 是障礙的位置與寬度。 */
static void spawn_coins(GameState *g, float x, float w, float floor_y, bool can_arc,
                        float gap, float speed)
{
    int   count = rng_range(g, COIN_GROUP_MIN, COIN_GROUP_MAX);
    bool  arc = can_arc && rng_float(g) < COIN_ARC_CHANCE;
    float center = arc ? x + w / 2.0f : x + w + gap / 2.0f;
    float body_y = floor_y - PLAYER_STAND_H / 2.0f;

    for (int i = 0; i < count; i++) {
        float offset = ((float)i - (float)(count - 1) / 2.0f) * COIN_SPACING;
        /* 玩家在正上方到達最高點時，身體中心經過的路徑 */
        float y = arc ? body_y - jump_height(JUMP_SPEED / GRAVITY + offset / speed) : body_y;
        add_coin(g, center + offset, y);
    }
}

/* 磁鐵期間在地面放一枚金幣，和障礙或原有的金幣重疊就不放 */
static void add_trail_coin(GameState *g, float x)
{
    float y = GROUND_Y - PLAYER_STAND_H / 2.0f;
    Box   box = { x - COIN_RADIUS - 4.0f, y - COIN_RADIUS, 2.0f * COIN_RADIUS + 8.0f, 2.0f * COIN_RADIUS };
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        const Obstacle *o = &g->obstacles[i];
        if (game_obstacle_solid(o) && overlaps(box, game_obstacle_box(o))) return;
    }
    for (int i = 0; i < MAX_COINS; i++) {
        const Coin *c = &g->coins[i];
        if (c->active && fabsf(c->x - x) < 2.0f * COIN_RADIUS && fabsf(c->y - y) < 2.0f * COIN_RADIUS) return;
    }
    add_coin(g, x, y);
}

/* 剛撿到磁鐵：從玩家到畫面右邊的地面先鋪滿 */
static void pave_screen(GameState *g)
{
    float x = PLAYER_X + PLAYER_STAND_W;
    for (; x < LOGIC_WIDTH; x += COIN_SPACING) add_trail_coin(g, x);
    g->magnet_trail = x - LOGIC_WIDTH;
}

/* 磁鐵期間，畫面右邊持續補上地面的金幣 */
static void pave_ahead(GameState *g, float dx)
{
    g->magnet_trail -= dx;
    while (g->magnet_trail <= 0.0f) {
        add_trail_coin(g, LOGIC_WIDTH + g->magnet_trail);
        g->magnet_trail += COIN_SPACING;
    }
}

static bool is_jumped_over(const Obstacle *o)
{
    return o->type == OBSTACLE_SMALL || o->type == OBSTACLE_LARGE;
}

/* 道具放在空檔中間，站著跑就撿得到 */
static void add_item(GameState *g, float x)
{
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (g->items[i].active) continue;
        g->items[i] = (Item){
            .active = true,
            .type = rng_float(g) < ITEM_MAGNET_CHANCE ? ITEM_MAGNET : ITEM_SHIELD,
            .x = x, .y = GROUND_Y - PLAYER_STAND_H / 2.0f,
        };
        return;
    }
}

static void spawn_single(GameState *g, float x)
{
    Obstacle o = make_obstacle(g, x, GROUND_Y, g->speed);
    float gap = random_gap(g, g->speed);
    float w = add_obstacle_run(g, &o, g->speed, 2.0f * LOGIC_WIDTH, true).w;

    /* 到了道具的距離，就放在這組障礙後面的空檔，這個空檔不放金幣。
     * 距離是固定刻度（500、1000…公尺），延後不會累積，平均仍是每 500 公尺一個。 */
    if (g->distance >= g->next_item_distance) {
        add_item(g, x + w + gap / 2.0f);
        g->next_item_distance += ITEM_INTERVAL_METERS * PX_PER_METER;
    } else if (magnet_on(g) || rng_float(g) < COIN_GROUP_CHANCE) {
        spawn_coins(g, x, w, GROUND_Y, is_jumped_over(&o), gap, g->speed);
    }
    g->spawn_distance += w + gap;
}

/* 陷阱與預告的金幣：拱形代表跳，中間往下凹代表蹲 */
static void spawn_trap(GameState *g, float x)
{
    bool  below = rng_range(g, 0, 1) == 0;
    float speed = g->speed;
    Obstacle o = {
        .active = true, .type = below ? OBSTACLE_TRAP_BELOW : OBSTACLE_TRAP_ABOVE, .count = 1,
        .x = x, .y = below ? GROUND_Y - TRAP_H : 0.0f,
        .w = TRAP_W, .h = below ? TRAP_H : GROUND_Y - FLYING_MID,
        .hidden = 1.0f, .floor_y = GROUND_Y,
    };
    Run   run = add_obstacle_run(g, &o, speed, 2.0f * LOGIC_WIDTH, true);
    float w = run.w;

    /* 從第一個陷阱前方排到最後一個後方 */
    float first = x + TRAP_W / 2.0f, last = x + w - TRAP_W / 2.0f;
    float lead = speed * TRAP_COIN_SECONDS * (float)(TRAP_COINS / 2);
    int   count = TRAP_COINS + (int)((last - first) / (speed * TRAP_COIN_SECONDS) + 0.5f);
    float spacing = (last - first + 2.0f * lead) / (float)(count - 1);

    for (int i = 0; i < count; i++) {
        float cx = first - lead + spacing * (float)i;
        float height;
        if (below) {
            height = PLAYER_STAND_H / 2.0f + jump_height(JUMP_SPEED / GRAVITY + (cx - first) / speed);
        } else {
            float outside = cx < first ? first - cx : cx > last ? cx - last : 0.0f;
            float steps_up = outside / spacing - 1.0f;
            height = PLAYER_DUCK_H / 2.0f + (steps_up > 0.0f ? 13.0f * steps_up : 0.0f);

            /* 空隙型：軌跡在空隙中間升高，提示可以站起來 */
            for (int n = 1; run.spaced && n < run.count; n++) {
                float middle = first + run.step * ((float)n - 0.5f);
                float half = (run.step - TRAP_W) / 4.0f;
                if (cx > middle - half && cx < middle + half) height = STAND_COIN_HEIGHT;
            }
        }
        add_coin(g, cx, GROUND_Y - height);
    }
    g->spawn_distance += w + random_gap(g, speed);
}

static void spawn_wall(GameState *g, float x)
{
    Obstacle o = {
        .active = true, .type = OBSTACLE_WALL, .count = 1,
        .x = x, .y = 0.0f, .w = WALL_W, .h = GROUND_Y,
        .floor_y = GROUND_Y,
    };
    add_obstacle(g, &o);
    g->spawn_distance += WALL_W + random_gap(g, g->speed);
}

static void add_road(GameState *g, float x, float w)
{
    for (int i = 0; i < MAX_ROADS; i++) {
        if (!g->roads[i].active) {
            g->roads[i] = (Road){ true, x, GROUND_Y - ROAD_HEIGHT, w };
            return;
        }
    }
}

typedef struct {
    float start, end;           /* 相對於道路入口 */
} Hole;

/* 上層：障礙與洞隨機穿插，每個之後都留間距。回傳道路總長。 */
static float spawn_upper_lane(GameState *g, float x, bool coins, Hole *holes, int hole_count)
{
    float top = GROUND_Y - ROAD_HEIGHT;
    int   obstacles_left = rng_range(g, ROAD_OBSTACLES_MIN, ROAD_OBSTACLES_MAX);
    int   holes_left = hole_count;
    float at = g->speed * ROAD_ENTRY_SECONDS;
    float section_start = 0.0f;

    while (obstacles_left + holes_left > 0) {
        float speed = speed_after(g, at);
        float gap = random_gap(g, speed);
        float w;
        bool  can_arc = true;

        if (rng_range(g, 1, obstacles_left + holes_left) <= holes_left) {
            w = PLAYER_STAND_W + speed * ROAD_HOLE_SECONDS;
            add_road(g, x + section_start, at - section_start);
            section_start = at + w;
            holes[hole_count - holes_left] = (Hole){ at, at + w };
            holes_left--;
        } else {
            Obstacle o = make_obstacle(g, x + at, top, speed);
            w = add_obstacle_run(g, &o, speed, 2.0f * LOGIC_WIDTH, coins).w;
            can_arc = is_jumped_over(&o);
            obstacles_left--;
        }
        if (coins) spawn_coins(g, x + at, w, top, can_arc, gap, speed);
        at += w + gap;
    }
    add_road(g, x + section_start, at - section_start);
    return at;
}

/* 下層的障礙。避開洞的正下方與後面一小段，讓掉下來的玩家有時間反應。 */
static void spawn_lower_lane(GameState *g, float x, float length, bool coins,
                             const Hole *holes, int hole_count)
{
    float at = random_gap(g, g->speed);
    for (;;) {
        for (int i = 0; i < hole_count; i++) {
            float safe = holes[i].end + speed_after(g, at) * ROAD_HOLE_SAFE_SECONDS;
            if (at + HANGING_W > holes[i].start && at < safe) at = safe;
        }
        float speed = speed_after(g, at);
        if (at + HANGING_W + speed * GAP_SECONDS >= length) return;

        /* 連續的吊掛障礙要在同一段路面底下 */
        float max_w = length - speed * GAP_SECONDS - at;
        for (int i = 0; i < hole_count; i++) {
            if (holes[i].start > at && holes[i].start - at < max_w) max_w = holes[i].start - at;
        }

        bool allow_spike = true;
        for (int i = 0; i < hole_count; i++) {
            float before_hole = holes[i].start - (at + SPIKE_W);
            if (before_hole > 0.0f && before_hole < speed * SPIKE_HOLE_SECONDS) allow_spike = false;
        }
        Obstacle o = make_lower_obstacle(g, x + at, allow_spike);
        float gap = random_gap(g, speed);
        float w = add_obstacle_run(g, &o, speed, max_w, coins).w;
        if (coins && at + w + gap < length) spawn_coins(g, o.x, w, GROUND_Y, false, gap, speed);
        at += w + gap;
    }
}

/* 一次生成整條道路，以及上下兩層的障礙與金幣。 */
static void spawn_road(GameState *g, float x)
{
    /* 金幣：只有上層、只有下層、兩層都有，機率相同。磁鐵期間兩層都有。 */
    int  reward = rng_range(g, 0, 2);
    if (magnet_on(g)) reward = 2;
    Hole holes[ROAD_HOLES_MAX];
    int  hole_count = rng_float(g) < ROAD_HOLE_CHANCE ? rng_range(g, 1, ROAD_HOLES_MAX) : 0;

    float length = spawn_upper_lane(g, x, reward != 1, holes, hole_count);
    spawn_lower_lane(g, x, length, reward != 0, holes, hole_count);
    g->spawn_distance += length + speed_after(g, length) * ROAD_EXIT_SECONDS;
}

static void spawn(GameState *g, float x)
{
    int free_sections = 0;
    for (int i = 0; i < MAX_ROADS; i++) free_sections += !g->roads[i].active;

    /* 該放道具了：這次一定是一般障礙，道具放在它後面的空檔 */
    if (g->distance >= g->next_item_distance) {
        spawn_single(g, x);
    } else if (g->score >= ROAD_MIN_METERS && free_sections > ROAD_HOLES_MAX && rng_float(g) < ROAD_CHANCE) {
        spawn_road(g, x);
    } else if (g->score >= TRAP_MIN_METERS && rng_float(g) < TRAP_CHANCE && !magnet_on(g)) {
        /* 磁鐵會吸走預告的金幣，所以期間不放陷阱 */
        spawn_trap(g, x);
    } else if (g->score >= g->settings.wall_min_meters && rng_float(g) < g->settings.wall_chance) {
        spawn_wall(g, x);
    } else {
        spawn_single(g, x);
    }
}

/* ---------- 遊戲中 ---------- */

/* 玩家目前水平位置上的路面，沒有則回傳 NULL。洞比玩家寬，所以最多只會有一段。 */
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
    g->player.land_time = 0.0f;
    g->player.land_y = y;
    g->player.land_speed = fmaxf(g->player.vy, 0.0f);
    g->player.y = y;
    g->player.vy = 0.0f;
    g->player.on_ground = true;
    g->events |= EVENT_LAND;
}

/* 路面的前緣（入口或洞的另一側）移到玩家身上時，若身體卡在路面的高度，就決定走上層或下層。 */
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
        p->jump_time = 0.0f;
        p->jump_y = p->y;
        g->events |= EVENT_JUMP;
    } else if (p->on_ground && p->y < GROUND_Y && !road) {
        p->on_ground = false;   /* 走到洞或道路盡頭，開始落下 */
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

/* 被撞飛的障礙：拋物線往右上飛並旋轉，離開畫面就消失 */
static void fly_knocked(Obstacle *o, float dt)
{
    o->x += o->vx * dt;
    o->y += o->vy * dt + 0.5f * KNOCK_GRAVITY * dt * dt;
    o->vy += KNOCK_GRAVITY * dt;
    o->angle += o->spin * dt;
    float reach = o->w > o->h ? o->w : o->h;       /* 旋轉後最多伸出這麼遠 */
    if (o->x - reach > LOGIC_WIDTH || o->y - reach > LOGIC_HEIGHT) o->active = false;
}

static void update_world(GameState *g, float dt)
{
    g->speed += SPEED_GAIN * dt;
    if (g->speed > SPEED_MAX) g->speed = SPEED_MAX;

    float dx = g->speed * dt * (game_dashing(g) ? DASH_SPEED_SCALE : 1.0f);
    g->distance += dx;

    int old_score = g->score;
    g->score = (int)(g->distance / PX_PER_METER);
    if (g->score / MILESTONE_METERS > old_score / MILESTONE_METERS) g->events |= EVENT_MILESTONE;

    for (int i = 0; i < MAX_OBSTACLES; i++) {
        Obstacle *o = &g->obstacles[i];
        if (o->knocked) {
            fly_knocked(o, dt);
            continue;
        }
        o->x -= dx;
        if (o->x + o->w < 0.0f) o->active = false;
        if (o->shattered) {                         /* 粒子跟著地面捲動 */
            o->shatter_time += dt;
            if (o->shatter_time >= SHATTER_SECONDS) o->active = false;
            continue;
        }
        /* 磁鐵期間預告的金幣會被吸走，已經生成的陷阱直接刺出 */
        bool near = o->x - (PLAYER_X + PLAYER_STAND_W) <= g->speed * TRAP_REVEAL_SECONDS;
        if (o->hidden > 0.0f && (near || magnet_on(g))) {
            o->hidden -= dt / TRAP_THRUST_SECONDS;
            if (o->hidden < 0.0f) o->hidden = 0.0f;
        }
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
    for (int i = 0; i < MAX_ITEMS; i++) {
        Item *item = &g->items[i];
        item->x -= dx;
        if (item->x + ITEM_SIZE / 2.0f < 0.0f) item->active = false;
    }

    g->spawn_distance -= dx;
    if (g->spawn_distance <= 0.0f) spawn(g, LOGIC_WIDTH + g->spawn_distance);
    if (magnet_on(g)) pave_ahead(g, dx);        /* 在生成之後，才避得開新的障礙 */
}

/* ---------- 角色技能 ---------- */

/* B：已經出現在畫面上的障礙都變成金幣，畫面外的等進入畫面再變 */
static void convert_on_screen(GameState *g)
{
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        Obstacle *o = &g->obstacles[i];
        if (game_obstacle_solid(o) && o->x < LOGIC_WIDTH) obstacle_to_coins(g, o);
    }
}

/* C：飛到衝刺高度後維持水平。期間不受重力、不能操作。 */
static void update_dash(GameState *g, float dt)
{
    Player *p = &g->player;
    float target = GROUND_Y - DASH_HEIGHT;
    float move = DASH_RISE_SPEED * dt;
    p->on_ground = false;
    p->ducking = false;
    p->vy = 0.0f;
    if (fabsf(p->y - target) <= move) p->y = target;
    else p->y += p->y > target ? -move : move;
}

float game_dash_shield_x(float y)
{
    float center_x = PLAYER_X + PLAYER_STAND_W / 2.0f;
    float half = GROUND_Y / 2.0f;
    float t = (y - half) / half;
    if (t <= -1.0f || t >= 1.0f) return center_x;
    return center_x + DASH_SHIELD_REACH * sqrtf(1.0f - t * t);
}

/* C 衝刺時，碰到前方防護罩的障礙都被撞飛，所有種類都一樣。
 * 障礙最接近圓弧中間的那一點，在圓弧前緣的左邊就算碰到；已經在玩家後方的不管。 */
static void knock_obstacles(GameState *g)
{
    float middle = GROUND_Y / 2.0f;
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        Obstacle *o = &g->obstacles[i];
        if (!game_obstacle_solid(o) || o->x + o->w <= PLAYER_X) continue;
        float y = middle < o->y ? o->y : middle > o->y + o->h ? o->y + o->h : middle;
        if (o->x >= game_dash_shield_x(y)) continue;
        o->knocked = true;
        o->hidden = 0.0f;                           /* 藏著的陷阱整個飛出來 */
        o->vx = KNOCK_SPEED_X * (1.0f + KNOCK_RANDOM * rng_float(g));
        o->vy = -KNOCK_SPEED_Y * (1.0f + KNOCK_RANDOM * rng_float(g));
        o->angle = 0.0f;
        o->spin = KNOCK_SPIN * (1.0f + KNOCK_RANDOM * rng_float(g)) * (rng_float(g) < 0.5f ? -1.0f : 1.0f);
        g->events |= EVENT_KNOCK;
    }
}

/* C 衝刺結束：開始落下。落地的位置到落地後 DASH_SAFE_SECONDS 內的障礙先變成金幣，
 * 之後的生成也排在這段之後，避免一落地就撞上。落在上層路面或洞裡都交給一般的落下處理。 */
static void end_dash(GameState *g)
{
    Player *p = &g->player;
    p->on_ground = false;
    p->vy = 0.0f;

    float fall = sqrtf(2.0f * (GROUND_Y - p->y) / GRAVITY);     /* 落到地面最久要多久 */
    float safe_x = PLAYER_X + PLAYER_STAND_W + g->speed * (fall + DASH_SAFE_SECONDS);
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        Obstacle *o = &g->obstacles[i];
        if (game_obstacle_solid(o) && o->x < safe_x && o->x + o->w > PLAYER_X) obstacle_to_coins(g, o);
    }
    if (g->spawn_distance < safe_x - LOGIC_WIDTH) g->spawn_distance = safe_x - LOGIC_WIDTH;
}

/* A 沒有技能。B、C 依前進的距離累積能量，集滿就自動發動；技能期間不累積。 */
static void update_skill(GameState *g, float moved, float dt)
{
    CharacterId who = g->progress.character_selected;
    if (game_skill_seconds(who) <= 0.0f) return;

    if (game_skill_active(g)) {
        g->skill_time -= dt;
        if (g->skill_time <= 0.0f) {
            g->skill_time = 0.0f;
            if (who == CHARACTER_C) end_dash(g);
        }
        return;
    }

    g->skill_energy += moved / ((float)g->settings.skill_energy_meters * PX_PER_METER);
    if (g->skill_energy < 1.0f) return;
    g->skill_energy = 0.0f;
    g->skill_time = game_skill_seconds(who);
    g->events |= EVENT_SKILL;
}

static void update_playing(GameState *g, const GameInput *in, float dt)
{
    if (in->pause_pressed || in->back_pressed) {
        set_phase(g, PHASE_PAUSED);
        return;
    }

    g->player.jump_time = fminf(g->player.jump_time + dt, PLAYER_ANIM_IDLE);
    g->player.land_time = fminf(g->player.land_time + dt, PLAYER_ANIM_IDLE);
    if (g->shield_time > 0.0f) {
        g->shield_time -= dt;
        if (g->shield_time < 0.0f) g->shield_time = 0.0f;
    }

    /* 衝刺期間不能操作，按鍵都不理會 */
    if (game_dashing(g)) update_dash(g, dt);
    else update_player(g, in, dt);

    float from = g->distance;
    update_world(g, dt);
    if (!game_dashing(g)) {
        break_wall(g, in->wall_pressed);
        enter_road(g);
    }

    bool had_magnet = magnet_on(g);
    collect_items(g);
    update_skill(g, g->distance - from, dt);
    if (game_dashing(g)) {
        update_dash(g, 0.0f);                       /* 剛發動：放開地面，這一刻就不會被撞 */
        knock_obstacles(g);
    }
    if (magnet_on(g) && !had_magnet) pave_screen(g);
    if (game_skill_active(g) && g->progress.character_selected == CHARACTER_B) convert_on_screen(g);
    pull_coins(g, dt, magnet_on(g));
    if (g->magnet_time > 0.0f) {
        g->magnet_time -= dt;
        if (g->magnet_time < 0.0f) g->magnet_time = 0.0f;
    }
    collect_coins(g);

    /* 技能期間不會撞到：B 的障礙已經變成金幣，C 衝刺中無敵 */
    if (g->invincible_time > 0.0f) {
        g->invincible_time -= dt;
        if (g->invincible_time < 0.0f) g->invincible_time = 0.0f;
    } else if (!game_skill_active(g) && hits_obstacle(g)) {
        if (g->shield_ready) {          /* 護盾擋下，接著短暫無敵，才能離開障礙 */
            g->shield_ready = false;
            g->shield_time = 0.0f;
            g->invincible_time = SHIELD_INVINCIBLE;
            g->events |= EVENT_SHIELD;
        } else {
            record_score(g);
            g->events |= EVENT_DEATH;
            set_phase(g, PHASE_GAME_OVER);
        }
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
    case MENU_CHARACTER:
        g->character_cursor = (int)g->progress.character_selected;
        for (int id = 0; id < CHARACTER_COUNT; id++) g->unlock_fade[id] = 0.0f;
        set_phase(g, PHASE_CHARACTER);
        break;
    case MENU_SHOP:
        /* 游標停在戴著的配件，沒戴就停在第一個 */
        g->accessory_cursor = g->progress.accessory_selected == ACCESSORY_NONE ? 0 : g->progress.accessory_selected;
        for (int id = 0; id < ACCESSORY_COUNT; id++) g->buy_fade[id] = 0.0f;
        set_phase(g, PHASE_SHOP);
        break;
    case MENU_HELP:
        g->reset_armed = false;
        g->reset_notice = 0.0f;
        set_phase(g, PHASE_HELP);
        break;
    case MENU_QUIT:      g->quit_requested = true; break;
    case MENU_COUNT:     break;
    }
}

/* 操作說明頁：按一次重設鍵要求確認，再按一次才重設；確認時按 ESC 或 Enter 取消 */
static void update_help(GameState *g, const GameInput *in, float dt)
{
    g->reset_notice = fmaxf(g->reset_notice - dt, 0.0f);

    if (in->reset_pressed) {
        if (g->reset_armed) {
            g->progress = game_new_progress();
            g->reset_armed = false;
            g->reset_notice = RESET_NOTICE_SECONDS;
            g->events |= EVENT_RESET;
        } else {
            g->reset_armed = true;
            g->reset_notice = 0.0f;
        }
    } else if (in->back_pressed || in->confirm_pressed) {
        if (g->reset_armed) g->reset_armed = false;
        else set_phase(g, PHASE_MENU);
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

Settings game_default_settings(void)
{
    return (Settings){ .unlock_meters_b = UNLOCK_METERS_B, .unlock_meters_c = UNLOCK_METERS_C,
                       .skill_energy_meters = SKILL_ENERGY_METERS, .wall_min_meters = WALL_MIN_METERS,
                       .wall_chance = WALL_CHANCE };
}

Progress game_new_progress(void)
{
    return (Progress){ .characters_unlocked = 1u << CHARACTER_A, .character_selected = CHARACTER_A,
                       .accessory_selected = ACCESSORY_NONE };
}

void game_close(GameState *g)
{
    if (g->phase == PHASE_PLAYING || g->phase == PHASE_PAUSED) {
        record_score(g);
        set_phase(g, PHASE_MENU);
    }
}

void game_init(GameState *g, uint32_t seed)
{
    *g = (GameState){0};
    g->phase = PHASE_MENU;
    g->player = new_player();
    g->speed = SPEED_START;
    g->progress = game_new_progress();
    g->settings = game_default_settings();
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
    case PHASE_CHARACTER:
        shop_tick(g, dt);
        if (in->back_pressed) set_phase(g, PHASE_MENU);
        else shop_character_update(g, in);
        break;
    case PHASE_SHOP:
        shop_tick(g, dt);
        if (in->back_pressed) set_phase(g, PHASE_MENU);
        else shop_accessory_update(g, in);
        break;
    case PHASE_HELP:      update_help(g, in, dt); break;
    }
}

unsigned game_take_events(GameState *g)
{
    unsigned events = g->events;
    g->events = 0;
    return events;
}
