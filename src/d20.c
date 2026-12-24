#include "d20.h"
#include <string.h>
uint8_t d20_speed_tiles(unsigned int feet)
{
    unsigned int tiles = feet / D20_FEET_PER_TILE;
    return (uint8_t)(tiles > 255u ? 255u : tiles);
}
static int ab(int x) { return x < 0 ? -x : x; }
static bool inside(int x, int y) { return x >= 0 && y >= 0 && x < D20_W && y < D20_H; }
static bool occupied(const D20Battle *b, int x, int y, int except)
{
    for (int i = 0; i < b->count; i++) {
        const D20Unit *u = &b->units[i];
        if (i != except && u->deployed && u->hp > 0 && u->x == x && u->y == y) return true;
    }
    return false;
}
static bool free_tile(const D20Battle *b, int x, int y, int except)
{ return inside(x, y) && b->map[y][x] != '#' && !occupied(b, x, y, except); }
void d20_init(D20Battle *b, uint32_t seed)
{
    memset(b, 0, sizeof(*b));
    b->cursor = -1; b->selected = -1; b->rng = seed ? seed : 0xC0FFEEu;
    b->max_trainers = 3; b->max_pokemon_per_trainer = 2;
    for (int y = 0; y < D20_H; y++) for (int x = 0; x < D20_W; x++) b->map[y][x] = '.';
}
bool d20_party_limits(D20Battle *b, unsigned int trainers, unsigned int pokemon_per_trainer)
{
    unsigned int humans = 0;
    if (!b || b->started || trainers == 0 || trainers > D20_MAX ||
        pokemon_per_trainer == 0 || pokemon_per_trainer > D20_MAX - 1) return false;
    for (int i = 0; i < b->count; i++) {
        if (b->units[i].role == HUMAN) {
            unsigned int owned = 0;
            humans++;
            for (int j = 0; j < b->count; j++)
                if (b->units[j].role == POKEMON && b->units[j].owner == i) owned++;
            if (owned > pokemon_per_trainer) return false;
        }
    }
    if (humans > trainers) return false;
    b->max_trainers = (uint8_t)trainers;
    b->max_pokemon_per_trainer = (uint8_t)pokemon_per_trainer;
    return true;
}
bool d20_apply_template(D20Battle *b, int actor, const D20ActorTemplate *t)
{
    D20Unit *u;
    if (!b || !t || b->started || actor < 0 || actor >= b->count ||
        t->hp <= 0 || t->ac <= 0 || t->ac > 30 ||
        t->proficiency == 0 || t->proficiency > 9 ||
        t->speed_feet == 0 || t->speed_feet > 120)
        return false;
    for (int i = 0; i < ABILITIES; i++)
        if (t->stats[i] < 1 || t->stats[i] > 30) return false;
    u = &b->units[actor];
    memcpy(u->stats, t->stats, sizeof(u->stats));
    u->hp = u->max_hp = t->hp;
    u->ac = t->ac;
    u->speed = d20_speed_tiles(t->speed_feet);
    u->proficiency = t->proficiency;
    return true;
}
int d20_mod(int s) { return s >= 10 ? (s - 10) / 2 : -((11 - s) / 2); }
int d20_roll(D20Battle *b, int sides)
{
    if (!b || sides < 1) return 0;
    b->rng ^= b->rng << 13; b->rng ^= b->rng >> 17; b->rng ^= b->rng << 5;
    return (int)(b->rng % (uint32_t)sides) + 1;
}
int d20_add(D20Battle *b, D20Role role, int owner, int x, int y, bool deployed)
{
    int humans = 0, owned = 0, id;
    D20Unit *u;
    if (!b || b->started || b->count >= D20_MAX || !inside(x, y) ||
        (unsigned int)role > (unsigned int)ENEMY) return -1;
    for (int i = 0; i < b->count; i++) {
        humans += b->units[i].role == HUMAN;
        owned += b->units[i].role == POKEMON && b->units[i].owner == owner;
    }
    if (role == HUMAN && (!deployed || owner != -1 || humans >= b->max_trainers)) return -1;
    if (role == POKEMON && (deployed || owner < 0 || owner >= b->count ||
                            b->units[owner].role != HUMAN || owned >= b->max_pokemon_per_trainer)) return -1;
    if (role == ENEMY && (!deployed || owner != -1)) return -1;
    if (deployed && !free_tile(b, x, y, -1)) return -1;
    id = b->count++; u = &b->units[id]; memset(u, 0, sizeof(*u));
    u->x = (int8_t)x; u->y = (int8_t)y; u->owner = (int8_t)owner;
    u->role = (uint8_t)role; u->team = role == ENEMY ? 1 : 0; u->deployed = deployed;
    u->hp = u->max_hp = role == HUMAN ? 24 : 18;
    u->ac = role == ENEMY ? 12 : 13; u->speed = d20_speed_tiles(30); u->proficiency = 2; u->ready_round = 1;
    for (int a = 0; a < ABILITIES; a++) u->stats[a] = 10;
    return id;
}
bool d20_wall(D20Battle *b, int x, int y, bool blocked)
{
    if (!b || !inside(x, y) || (blocked && occupied(b, x, y, -1))) return false;
    b->map[y][x] = blocked ? '#' : '.'; return true;
}
static void insert_turn(D20Battle *b, int id)
{
    int p = 0;
    D20Unit *u = &b->units[id];
    while (p < b->order_count) {
        D20Unit *o = &b->units[b->order[p]];
        if (u->initiative > o->initiative ||
           (u->initiative == o->initiative && d20_mod(u->stats[DEX]) > d20_mod(o->stats[DEX]))) break;
        p++;
    }
    for (int j = b->order_count; j > p; j--) b->order[j] = b->order[j - 1];
    b->order[p] = (int8_t)id; b->order_count++;
    if (p <= b->cursor) b->cursor++;
}
bool d20_start(D20Battle *b)
{
    int humans = 0, foes = 0;
    if (!b || b->started) return false;
    for (int i = 0; i < b->count; i++) if (b->units[i].deployed && b->units[i].hp > 0) {
        if (b->units[i].team) foes++;
        else if (b->units[i].role == HUMAN) humans++;
    }
    if (!humans || !foes) return false;
    /* d20_next increments the round when wrapping from cursor -1 to 0.
     * Start at zero so the first initiative turn belongs to round one. */
    b->round = 0; b->cursor = -1; b->started = 1;
    for (int i = 0; i < b->count; i++) if (b->units[i].deployed && b->units[i].hp > 0 && b->units[i].role != POKEMON) {
        D20Unit *u = &b->units[i];
        u->initiative = (int16_t)(d20_roll(b, 20) + d20_mod(u->stats[DEX]));
        insert_turn(b, i);
    }
    return d20_next(b);
}
int d20_current(const D20Battle *b)
{
    if (!b || !b->started || b->outcome != FIGHTING || b->cursor < 0 ||
        b->cursor >= b->order_count) return -1;
    return b->order[b->cursor];
}
int d20_actor(const D20Battle *b)
{
    if (d20_current(b) < 0) return -1;
    return b->selected;
}
bool d20_select(D20Battle *b, int actor)
{
    int owner = d20_current(b);
    if (owner < 0 || actor < 0 || actor >= b->count) return false;
    if (actor == owner) { b->selected = (int8_t)owner; return true; }
    D20Unit *p = &b->units[actor];
    if (b->units[owner].role != HUMAN || p->role != POKEMON ||
        p->owner != owner || !p->deployed || p->hp <= 0 ||
        p->ready_round > b->round || !p->commanded) return false;
    b->selected = (int8_t)actor;
    return true;
}
bool d20_command(D20Battle *b, int owner, int pokemon, bool spendBonus)
{
    D20Unit *h, *p;
    if (!b || owner < 0 || owner >= b->count ||
        d20_current(b) != owner || pokemon < 0 || pokemon >= b->count) return false;
    h = &b->units[owner]; p = &b->units[pokemon];
    if (h->role != HUMAN || h->hp <= 0 || p->role != POKEMON ||
        p->owner != owner || !p->deployed || p->hp <= 0 ||
        p->ready_round > b->round || p->commanded ||
        (spendBonus ? !h->bonus : !h->action)) return false;
    if (spendBonus) h->bonus = 0; else h->action = 0;
    p->commanded = 1;
    p->dodging = 0;
    p->action = p->asleep ? 0 : 1;
    p->movement = p->asleep ? 0 : p->speed;
    p->asleep = 0;
    b->selected = (int8_t)pokemon;
    return true;
}
bool d20_next(D20Battle *b)
{
    if (!b || !b->started || b->outcome != FIGHTING || !b->order_count) return false;
    for (int tries = 0; tries < D20_MAX * 3; tries++) {
        D20Unit *u;
        b->cursor++;
        if (b->cursor >= b->order_count) { b->cursor = 0; b->round++; }
        u = &b->units[b->order[b->cursor]];
        if (!u->deployed || u->hp <= 0 || u->ready_round > b->round) continue;
        u->dodging = 0; /* Active Dodge ends at turn start, even if asleep. */
        u->action = u->asleep ? 0 : 1;
        u->bonus = u->asleep ? 0 : 1;
        u->reaction = u->asleep ? 0 : 1;
        u->movement = u->asleep ? 0 : u->speed;
        u->asleep = 0; /* One missed turn: prototype, not full 2024 condition. */
        b->selected = b->order[b->cursor];
        if (u->role == HUMAN) {
            for (int i = 0; i < b->count; i++) {
                D20Unit *p = &b->units[i];
                if (p->role != POKEMON || p->owner != b->selected ||
                    !p->deployed || p->hp <= 0) continue;
                p->commanded = 0;
                p->action = 0;
                p->movement = 0;
                p->dodging = 1; /* Default Dodge until a valid command. */
            }
        }
        return true;
    }
    return false;
}
unsigned d20_turn_preview(const D20Battle *b, int8_t *units, unsigned max)
{
    unsigned n = 0;
    if (!b || !units || !max || d20_current(b) < 0) return 0;
    units[n++] = b->order[b->cursor];
    for (int i = 1; i < b->order_count && n < max; i++) {
        int slot = b->cursor + i;
        unsigned round = b->round;
        if (slot >= b->order_count) { slot -= b->order_count; round++; }
        const D20Unit *u = &b->units[b->order[slot]];
        if (u->deployed && u->hp > 0 && u->ready_round <= round)
            units[n++] = b->order[slot];
    }
    return n;
}
bool d20_deploy(D20Battle *b, int owner, int pokemon, int x, int y)
{
    D20Unit *h, *p;
    if (!b || owner < 0 || owner >= b->count ||
        d20_current(b) != owner || d20_actor(b) != owner ||
        pokemon < 0 || pokemon >= b->count) return false;
    h = &b->units[owner]; p = &b->units[pokemon];
    if (h->role != HUMAN || h->hp <= 0 || !h->action || p->role != POKEMON || p->owner != owner ||
        p->deployed || p->hp <= 0 || ab(x-h->x) + ab(y-h->y) != 1 ||
        !free_tile(b, x, y, -1)) return false;
    h->action = 0; p->deployed = 1; p->x = (int8_t)x; p->y = (int8_t)y;
    p->ready_round = b->round + 1; /* No immediate attack after deployment. */
    p->initiative = h->initiative; /* Share the trainer initiative, no slot. */
    p->commanded = 0; p->dodging = 1;
    return true;
}
bool d20_dodge(D20Battle *b, int actor)
{
    if (!b || b->outcome != FIGHTING || actor < 0 || actor >= b->count ||
        d20_actor(b) != actor || d20_current(b) != actor)
        return false;
    D20Unit *u = &b->units[actor];
    if (!u->deployed || u->hp <= 0 || !u->action || !u->speed)
        return false;
    u->action = 0;
    u->dodging = 1;
    return true;
}
bool d20_dash(D20Battle *b, int actor)
{
    D20Unit *u;
    if (!b || actor < 0 || actor >= b->count || d20_actor(b) != actor)
        return false;
    u = &b->units[actor];
    if (!u->deployed || u->hp <= 0 || !u->action || !u->speed ||
        (unsigned int)u->movement + u->speed > 255u)
        return false;
    u->action = 0;
    u->movement = (uint8_t)(u->movement + u->speed);
    return true;
}
bool d20_walk(D20Battle *b, int actor, int x, int y)
{
    int distances[D20_W * D20_H], queue[D20_W * D20_H], head = 0, tail = 0, goal;
    const int dx[] = {1, -1, 0, 0}, dy[] = {0, 0, 1, -1};
    D20Unit *u;
    if (!b || actor < 0 || actor >= b->count ||
        d20_actor(b) != actor || !inside(x, y)) return false;
    u = &b->units[actor];
    if (!u->movement || !free_tile(b, x, y, actor) || (u->x == x && u->y == y)) return false;
    for (int i = 0; i < D20_W * D20_H; i++) distances[i] = -1;
    goal = y * D20_W + x;
    queue[tail++] = u->y * D20_W + u->x;
    distances[queue[0]] = 0;
    while (head < tail && distances[goal] == -1) {
        int v = queue[head++], vx = v % D20_W, vy = v / D20_W;
        for (int j = 0; j < 4; j++) {
            int nx = vx + dx[j], ny = vy + dy[j], next;
            if (!free_tile(b, nx, ny, actor)) continue;
            next = ny * D20_W + nx;
            if (distances[next] >= 0) continue;
            distances[next] = distances[v] + 1;
            queue[tail++] = next;
        }
    }
    if (distances[goal] < 1 || distances[goal] > u->movement) return false;
    u->movement = (uint8_t)(u->movement - distances[goal]);
    u->x = (int8_t)x; u->y = (int8_t)y; return true;
}
int d20_reach(const D20Battle *b, int actor, uint8_t dist[D20_H][D20_W])
{
    int queue[D20_W * D20_H], head = 0, tail = 0, count = 0;
    const int dx[] = {1, -1, 0, 0}, dy[] = {0, 0, 1, -1};
    const D20Unit *u;
    for (int y = 0; y < D20_H; y++)
        for (int x = 0; x < D20_W; x++) dist[y][x] = D20_UNREACHABLE;
    if (!b || actor < 0 || actor >= b->count || d20_actor(b) != actor) return 0;
    u = &b->units[actor];
    if (!u->movement || !inside(u->x, u->y)) return 0;
    dist[u->y][u->x] = 0;
    queue[tail++] = u->y * D20_W + u->x;
    while (head < tail) {
        int v = queue[head++], vx = v % D20_W, vy = v / D20_W;
        if (dist[vy][vx] >= u->movement) continue;
        for (int j = 0; j < 4; j++) {
            int nx = vx + dx[j], ny = vy + dy[j];
            if (!free_tile(b, nx, ny, actor) || dist[ny][nx] != D20_UNREACHABLE) continue;
            dist[ny][nx] = (uint8_t)(dist[vy][vx] + 1);
            queue[tail++] = ny * D20_W + nx;
            count++;
        }
    }
    dist[u->y][u->x] = D20_UNREACHABLE;
    return count;
}
bool d20_approach(D20Battle *b, int actor, int target)
{
    int distance[D20_W * D20_H], queue[D20_W * D20_H];
    const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    int head = 0, tail = 0, best = -1, bestDistance = D20_W * D20_H + 1;
    const D20Unit *a, *t;
    if (!b || actor < 0 || actor >= b->count || target < 0 || target >= b->count ||
        actor == target || d20_actor(b) != actor) return false;
    a = &b->units[actor]; t = &b->units[target];
    if (!a->deployed || a->hp <= 0 || !a->movement || !t->deployed ||
        t->hp <= 0 || a->team == t->team ||
        !inside(a->x, a->y) || !inside(t->x, t->y) ||
        ab(a->x - t->x) + ab(a->y - t->y) <= 1) return false;
    for (int i = 0; i < D20_W * D20_H; i++) distance[i] = -1;
    queue[tail++] = t->y * D20_W + t->x;
    distance[queue[0]] = 0;
    while (head < tail) {
        int tile = queue[head++], x = tile % D20_W, y = tile / D20_W;
        for (int i = 0; i < 4; i++) {
            int nx = x + dx[i], ny = y + dy[i], next;
            if (!free_tile(b, nx, ny, actor)) continue;
            next = ny * D20_W + nx;
            if (distance[next] >= 0) continue;
            distance[next] = distance[tile] + 1;
            queue[tail++] = next;
        }
    }
    for (int i = 0; i < 4; i++) {
        int nx = a->x + dx[i], ny = a->y + dy[i], next;
        if (!free_tile(b, nx, ny, actor)) continue;
        next = ny * D20_W + nx;
        if (distance[next] >= 0 && distance[next] < bestDistance) {
            bestDistance = distance[next];
            best = i;
        }
    }
    if (best < 0) return false;
    return d20_walk(b, actor, a->x + dx[best], a->y + dy[best]);
}
int d20_engagement_distance(const D20Battle *b, int actor, int target)
{
    int distance[D20_W * D20_H], queue[D20_W * D20_H];
    const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    int head = 0, tail = 0;
    const D20Unit *a, *t;
    if (!b || actor < 0 || target < 0 || actor >= b->count ||
        target >= b->count || actor == target) return -1;
    a = &b->units[actor]; t = &b->units[target];
    if (!a->deployed || !t->deployed || a->hp <= 0 || t->hp <= 0 ||
        a->team == t->team || !inside(a->x, a->y) || !inside(t->x, t->y)) return -1;
    for (int i = 0; i < D20_W * D20_H; i++) distance[i] = -1;
    queue[tail++] = a->y * D20_W + a->x;
    distance[queue[0]] = 0;
    while (head < tail) {
        int tile = queue[head++], x = tile % D20_W, y = tile / D20_W;
        if (ab(x - t->x) + ab(y - t->y) == 1) return distance[tile];
        for (int i = 0; i < 4; i++) {
            int nx = x + dx[i], ny = y + dy[i], next;
            if (!free_tile(b, nx, ny, actor)) continue;
            next = ny * D20_W + nx;
            if (distance[next] >= 0) continue;
            distance[next] = distance[tile] + 1;
            queue[tail++] = next;
        }
    }
    return -1;
}
bool d20_los(const D20Battle *b, int x0, int y0, int x1, int y1)
{
    int dx, dy, sx, sy, err;
    if (!b || !inside(x0, y0) || !inside(x1, y1)) return false;
    dx = ab(x1-x0); dy = ab(y1-y0); sx = x0 < x1 ? 1 : -1; sy = y0 < y1 ? 1 : -1;
    err = dx - dy;
    while (x0 != x1 || y0 != y1) {
        int twice = 2 * err;
        int previousX = x0, previousY = y0;
        if (twice > -dy) { err -= dy; x0 += sx; }
        if (twice < dx) { err += dx; y0 += sy; }
        /* Avoid seeing diagonally through a fully closed wall corner.
         * A single adjacent wall still allows visibility; cover can be
         * modelled separately once 5.5e cover rules are implemented. */
        if (previousX != x0 && previousY != y0 &&
            b->map[previousY][x0] == '#' &&
            b->map[y0][previousX] == '#') return false;
        if ((x0 != x1 || y0 != y1) && b->map[y0][x0] == '#') return false;
    }
    return true;
}
static void resolve_victory(D20Battle *b)
{
    bool allies = false, foes = false;
    for (int i = 0; i < b->count; i++) if (b->units[i].deployed && b->units[i].hp > 0) {
        if (b->units[i].team) foes = true;
        else if (b->units[i].role == HUMAN) allies = true;
    }
    if (!foes) b->outcome = ALLIES_WIN;
    else if (!allies) b->outcome = ENEMIES_WIN;
}
uint8_t d20_move_reach(D20Move move)
{
    switch (move) {
    case TACKLE: case QUICK_ATTACK: return 1;
    case VINE_WHIP: return 2;
    case SLEEP_POWDER: return 4;
    case THUNDERBOLT: return 5;
    default: return 0;
    }
}
D20AttackStatus d20_attack_status(const D20Battle *b, int actor, int target, D20Move move)
{
    const D20Unit *a, *t;
    uint8_t range = d20_move_reach(move);
    if (!b || actor < 0 || actor >= b->count || target < 0 || target >= b->count || !range)
        return D20_ATTACK_INVALID;
    if (d20_actor(b) != actor) return D20_ATTACK_NOT_TURN;
    a = &b->units[actor]; t = &b->units[target];
    if (!a->deployed || a->hp <= 0 || !a->action) return D20_ATTACK_NO_ACTION;
    if (!t->deployed || t->hp <= 0 || a->team == t->team) return D20_ATTACK_INVALID_TARGET;
    if (ab(a->x-t->x) + ab(a->y-t->y) > range) return D20_ATTACK_OUT_OF_RANGE;
    if (!d20_los(b, a->x, a->y, t->x, t->y)) return D20_ATTACK_BLOCKED;
    return D20_ATTACK_OK;
}
static D20Forecast attack_terms(const D20Unit *a, const D20Unit *t, D20Move move)
{
    D20Forecast f = {0};
    if (move == SLEEP_POWDER) {
        f.save = true;
        f.modifier = d20_mod(t->stats[CON]);
        f.threshold = 8 + a->proficiency + d20_mod(a->stats[WIS]);
    } else {
        D20Stat stat = move == THUNDERBOLT ? CHA : move == QUICK_ATTACK ? DEX : STR;
        int mod = d20_mod(a->stats[stat]);
        f.modifier = a->proficiency + mod;
        f.threshold = t->ac;
        f.disadvantage = t->dodging != 0;
        f.dice = move == THUNDERBOLT ? 2 : 1;
        f.sides = move == THUNDERBOLT ? 8 : 6;
        f.damage_mod = move == THUNDERBOLT ? 0 : mod;
    }
    return f;
}

static bool succeeds(const D20Forecast *f, int face)
{
    int total = face + f->modifier;
    if (f->save) return total < f->threshold;
    return face == 20 || (face != 1 && total >= f->threshold);
}

D20AttackStatus d20_forecast(const D20Battle *b, int actor, int target, D20Move move, D20Forecast *out)
{
    if (!out) return D20_ATTACK_INVALID;
    *out = (D20Forecast){0};
    D20AttackStatus status = d20_attack_status(b, actor, target, move);
    if (status != D20_ATTACK_OK) return status;
    *out = attack_terms(&b->units[actor], &b->units[target], move);
    int hits = 0;
    for (int face = 1; face <= 20; ++face)
        hits += succeeds(out, face);
    /* With disadvantage both dice must independently pass. */
    out->successes = hits * (out->disadvantage ? hits : 20);
    return D20_ATTACK_OK;
}

bool d20_attack_begin(D20Battle *b, int actor, int target, D20Move move,
                      D20PendingAttack *pending)
{
    D20Attack result = {0};
    D20Unit *a, *t;
    int roll, damage = 0;
    if (!pending || pending->active ||
        d20_attack_status(b, actor, target, move) != D20_ATTACK_OK)
        return false;
    a = &b->units[actor]; t = &b->units[target];
    D20Forecast terms = attack_terms(a, t, move);
    a->action = 0; result.legal = true;
    pending->active = true; pending->target = target; pending->move = move;
    roll = d20_roll(b, 20);
    result.first_roll = roll;
    /* Dodge imposes disadvantage on attacks, not on CON saving throws. */
    if (terms.disadvantage) {
        result.second_roll = d20_roll(b, 20);
        if (result.second_roll < roll) roll = result.second_roll;
    }
    result.natural = roll;
    result.total = roll + terms.modifier;
    result.threshold = terms.threshold;
    result.saving_throw = terms.save;
    result.crit = !terms.save && roll == 20;
    result.hit = succeeds(&terms, roll);
    if (!terms.save && result.hit) {
        result.damage_sides = terms.sides;
        result.damage_count = terms.dice * (result.crit ? 2 : 1);
        for (int i = 0; i < result.damage_count; i++) {
            result.faces[i] = d20_roll(b, terms.sides);
            damage += result.faces[i];
        }
        result.damage_mod = terms.damage_mod;
        damage += result.damage_mod;
        result.damage = damage < 0 ? 0 : damage;
    }
    pending->result = result;
    return true;
}
bool d20_attack_resolve(D20Battle *b, D20PendingAttack *pending)
{
    if (!b || !pending || !pending->active) return false;
    pending->active = false;
    if (b->outcome != FIGHTING || pending->target >= b->count ||
        !b->units[pending->target].deployed || b->units[pending->target].hp <= 0 ||
        !pending->result.legal) return false;
    D20Unit *target = &b->units[pending->target];
    if (!pending->result.hit) return true;
    if (pending->move == SLEEP_POWDER) {
        target->asleep = 1;
        return true;
    }
    if (pending->result.damage > target->hp)
        pending->result.damage = target->hp;
    target->hp -= (int16_t)pending->result.damage;
    resolve_victory(b);
    return true;
}
D20Attack d20_attack(D20Battle *b, int actor, int target, D20Move move)
{
    D20PendingAttack pending = {0};
    if (d20_attack_begin(b, actor, target, move, &pending))
        (void)d20_attack_resolve(b, &pending);
    return pending.result;
}
