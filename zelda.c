/*
 * The Legend of Zelda - remake fan para Flipper Zero
 *
 * Controles:
 *   Flechas         -> mover a Link
 *   OK (centro)     -> Boton A (espada)
 *   OK doble click  -> SELECT (cambiar objeto B)
 *   Atras           -> Boton B (usar objeto: bombas / bumeran)
 *   Atras doble     -> START (pausa / inventario / mapa)
 *   Atras mantener  -> Salir del juego
 */

#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <input/input.h>
#include <notification/notification_messages.h>
#include <stdlib.h>
#include <string.h>

#include "sprites.h"

#define TILE      8
#define MAP_W     16
#define MAP_H     7
#define HUD_H     8
#define PLAY_MAXX (MAP_W * TILE - 8) /* 120 */
#define PLAY_MAXY (MAP_H * TILE - 8) /* 48 */
#define FRAME_MS  33
#define DOUBLE_MS 280

#define MAX_EN 6
#define MAX_PR 10
#define MAX_PK 6

#define SCREEN_COUNT 14
#define SCR_START    4
#define SCR_CAVE     9
#define SCR_DUNGEON  10
#define SCR_BOSS     13

typedef enum { StTitle, StPlay, StPause, StGameOver, StWin } GameState;
typedef enum { DirDown, DirUp, DirLeft, DirRight } Dir;
typedef enum { EnNone, EnOctorok, EnTektite, EnKeese, EnStalfos, EnBoss, EnOldMan } EnemyType;
typedef enum {
    PkNone,
    PkRupee,
    PkRupee5,
    PkHeart,
    PkBombs,
    PkKey,
    PkSword,
    PkBoomerang,
    PkBombPack,
    PkHeartCont,
    PkTriforce
} PickupType;
typedef enum { PrNone, PrRock, PrFire, PrBeam, PrBoomerang, PrBomb, PrBlast } ProjType;
enum { BItemBomb = 0, BItemBoomerang = 1, BItemCount = 2 };

/* ------------------------------------------------------------------ */
/* Mundo                                                               */
/* ------------------------------------------------------------------ */
/* Leyenda: . suelo  T arbol  # roca  ~ agua  W muro  X muro agrietado
 *          L puerta cerrada  F fuego  C cueva  D mazmorra            */
static const char* const maps[SCREEN_COUNT][MAP_H] = {
    /* 0 */
    {"TTTTTTTTTTTTTTTT",
     "T...#......T...T",
     "T.~~~...#.......",
     "T.~~~...........",
     "T...........T...",
     "T..T.......##..T",
     "TTTTTTT..TTTTTTT"},
    /* 1 */
    {"TTTTTTTTTTTTTTTT",
     "T..##......##..T",
     ".......T........",
     "...T.......~~...",
     "................",
     "T.....T.....T..T",
     "TTTTTTT..TTTTTTT"},
    /* 2 - entrada a la mazmorra */
    {"################",
     "#.....###D###..#",
     "..............T#",
     "...T..........##",
     "...........#...#",
     "#..T...........#",
     "#######..#######"},
    /* 3 */
    {"TTTTTTT..TTTTTTT",
     "T..............T",
     "T..TT.....~~~...",
     "T.........~~~...",
     "T...........T...",
     "T.##...........T",
     "TTTTTTT..TTTTTTT"},
    /* 4 - inicio, cueva de la espada */
    {"TTTTTTT..TTTTTTT",
     "T..##C##......TT",
     "................",
     "......T.........",
     "................",
     "T..T........T..T",
     "TTTTTTT..TTTTTTT"},
    /* 5 */
    {"TTTTTTT..TTTTTTT",
     "T..............T",
     "..........~~~..T",
     "...T......~~~..T",
     "..........~~~..T",
     "T..............T",
     "TTTTTTT..TTTTTTT"},
    /* 6 */
    {"TTTTTTT..TTTTTTT",
     "T..............T",
     "T..##......#....",
     "T..##...........",
     "T.......T.......",
     "T..............T",
     "TTTTTTTTTTTTTTTT"},
    /* 7 */
    {"TTTTTTT..TTTTTTT",
     "T..............T",
     "...~~......~~...",
     "................",
     "...T.......T....",
     "T..............T",
     "TTTTTTTTTTTTTTTT"},
    /* 8 */
    {"TTTTTTT..TTTTTTT",
     "T..............T",
     "....#.....#....T",
     "...............T",
     "....#.....#....T",
     "T..............T",
     "TTTTTTTTTTTTTTTT"},
    /* 9 - cueva del anciano */
    {"WWWWWWWWWWWWWWWW",
     "W..............W",
     "W...F......F...W",
     "W..............W",
     "W..............W",
     "W..............W",
     "WWWWWWW..WWWWWWW"},
    /* 10 - mazmorra: entrada */
    {"WWWWWWW..WWWWWWW",
     "W..............W",
     "W...W......W...L",
     "W..............L",
     "W...W......W...L",
     "W..............W",
     "WWWWWWW..WWWWWWW"},
    /* 11 - mazmorra: sala del bumeran */
    {"WWWWWWWWWWWWWWWW",
     "W..............W",
     "W..WW......WW..W",
     "W..............W",
     "W..WW......WW..W",
     "W..............W",
     "WWWWWWW..WWWWWWW"},
    /* 12 - mazmorra: sala de bombas, muro agrietado arriba */
    {"WWWWWWWXXWWWWWWW",
     "W..............W",
     "...W........W..W",
     "...............W",
     "...W........W..W",
     "W..............W",
     "WWWWWWWWWWWWWWWW"},
    /* 13 - jefe */
    {"WWWWWWWWWWWWWWWW",
     "W..............W",
     "W..............W",
     "W..............W",
     "W..............W",
     "W..............W",
     "WWWWWWW..WWWWWWW"},
};

typedef struct {
    int8_t up, down, left, right;
} Links;

static const Links neighbors[SCREEN_COUNT] = {
    {-1, 3, -1, 1},  {-1, 4, 0, 2},   {-1, 5, 1, -1},   {0, 6, -1, 4},    {1, 7, 3, 5},
    {2, 8, 4, -1},   {3, -1, -1, 7},  {4, -1, 6, 8},    {5, -1, 7, -1},   {-1, 4, -1, -1},
    {11, 2, -1, 12}, {-1, 10, -1, -1}, {13, -1, 10, -1}, {-1, 12, -1, -1},
};

typedef struct {
    uint8_t type, tx, ty;
} Spawn;

static const Spawn spawns[SCREEN_COUNT][4] = {
    {{EnOctorok, 4, 4}, {EnOctorok, 10, 2}, {EnTektite, 13, 4}},
    {{EnOctorok, 5, 3}, {EnTektite, 9, 4}, {EnOctorok, 12, 2}},
    {{EnOctorok, 4, 3}, {EnOctorok, 10, 4}, {EnTektite, 6, 5}},
    {{EnOctorok, 6, 3}, {EnTektite, 4, 1}},
    {{0}},
    {{EnOctorok, 3, 4}, {EnOctorok, 13, 5}, {EnTektite, 4, 1}},
    {{EnTektite, 6, 3}, {EnTektite, 10, 4}, {EnOctorok, 13, 1}},
    {{EnOctorok, 3, 3}, {EnOctorok, 12, 3}, {EnTektite, 7, 4}},
    {{EnOctorok, 6, 3}, {EnTektite, 12, 1}, {EnOctorok, 8, 5}},
    {{EnOldMan, 7, 2}},
    {{EnKeese, 5, 1}, {EnKeese, 10, 1}, {EnKeese, 8, 5}},
    {{EnStalfos, 5, 3}, {EnStalfos, 10, 3}, {EnKeese, 7, 1}},
    {{EnStalfos, 6, 1}, {EnStalfos, 9, 5}, {EnKeese, 10, 3}},
    {{EnBoss, 12, 2}},
};

/* Recompensa al limpiar cada sala de la mazmorra */
static const uint8_t room_reward[SCREEN_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, PkSword, PkKey, PkBoomerang, PkBombPack, PkTriforce};

/* ------------------------------------------------------------------ */
/* Estado                                                              */
/* ------------------------------------------------------------------ */
typedef struct {
    uint8_t type;
    int16_t x, y;
    uint8_t dir;
    int8_t hp;
    uint16_t timer;
    uint8_t hurt, stun, active, aux;
    int8_t vx, vy;
} Enemy;

typedef struct {
    uint8_t type;
    int16_t x, y; /* coma fija 1/16 px */
    int16_t vx, vy;
    uint16_t timer;
    uint8_t active, aux;
} Proj;

typedef struct {
    uint8_t type;
    int16_t x, y;
    uint16_t timer;
    uint8_t active, permanent;
} Pickup;

typedef struct {
    GameState state;
    uint8_t screen;
    char tiles[MAP_H][MAP_W];

    int16_t px, py;
    uint8_t pdir, anim;
    int8_t hp, hp_max; /* en medios corazones */
    uint16_t rupees;
    uint8_t bombs, keys;
    bool has_sword, has_boomerang, has_bombs, has_triforce;
    int8_t bitem; /* -1 = ninguno */

    uint8_t attack, invuln, kb_t;
    int8_t kb_x, kb_y;

    Enemy en[MAX_EN];
    Proj pr[MAX_PR];
    Pickup pk[MAX_PK];

    bool cleared[SCREEN_COUNT], reward_taken[SCREEN_COUNT], opened[SCREEN_COUNT];

    bool held[4];
    int8_t last_dir;
    uint32_t ok_tick;
    bool back_pending;
    uint32_t back_tick;

    const char* msg;
    const char* msg2;
    uint16_t msg_t;

    uint8_t menu_sel, transition;
    uint32_t frame, rng;
    bool running;
    int16_t ret_x, ret_y;

    NotificationApp* notif;
} Game;

/* ------------------------------------------------------------------ */
/* Utilidades                                                          */
/* ------------------------------------------------------------------ */
static uint32_t rnd(Game* g) {
    uint32_t x = g->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng = x;
    return x;
}

static bool overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

static void dir_vec(uint8_t d, int* dx, int* dy) {
    *dx = (d == DirLeft) ? -1 : (d == DirRight) ? 1 : 0;
    *dy = (d == DirUp) ? -1 : (d == DirDown) ? 1 : 0;
}

static void show_msg(Game* g, const char* a, const char* b, uint16_t t) {
    g->msg = a;
    g->msg2 = b;
    g->msg_t = t;
}

static bool tile_solid(char t) {
    return t == 'T' || t == '#' || t == '~' || t == 'W' || t == 'X' || t == 'L' || t == 'F';
}

static int enemy_size(const Enemy* e) {
    return e->type == EnBoss ? 16 : 8;
}

/* devuelve 0 si esta fuera del mapa */
static char tile_at(Game* g, int x, int y) {
    if(x < 0 || y < 0 || x >= MAP_W * TILE || y >= MAP_H * TILE) return 0;
    return g->tiles[y / TILE][x / TILE];
}

static bool point_free(Game* g, int x, int y, bool player) {
    char t = tile_at(g, x, y);
    if(t == 0) {
        if(!player) return false;
        const Links* l = &neighbors[g->screen];
        if(x < 0) return l->left >= 0;
        if(x >= MAP_W * TILE) return l->right >= 0;
        if(y < 0) return l->up >= 0;
        return l->down >= 0;
    }
    if(!player && (t == 'C' || t == 'D')) return false;
    return !tile_solid(t);
}

static bool box_free(Game* g, int x, int y, int size, bool player) {
    int a = 1, b = size - 2;
    return point_free(g, x + a, y + a, player) && point_free(g, x + b, y + a, player) &&
           point_free(g, x + a, y + b, player) && point_free(g, x + b, y + b, player);
}

/* ------------------------------------------------------------------ */
/* Entidades                                                           */
/* ------------------------------------------------------------------ */
static Pickup* add_pickup(Game* g, uint8_t type, int x, int y, bool permanent) {
    for(int i = 0; i < MAX_PK; i++) {
        if(!g->pk[i].active) {
            Pickup* p = &g->pk[i];
            p->type = type;
            p->x = x;
            p->y = y;
            p->timer = 300;
            p->active = 1;
            p->permanent = permanent;
            return p;
        }
    }
    return NULL;
}

static Proj* add_proj(Game* g, uint8_t type, int x, int y, int vx, int vy, uint16_t timer) {
    for(int i = 0; i < MAX_PR; i++) {
        if(!g->pr[i].active) {
            Proj* p = &g->pr[i];
            p->type = type;
            p->x = x * 16;
            p->y = y * 16;
            p->vx = vx;
            p->vy = vy;
            p->timer = timer;
            p->active = 1;
            p->aux = 0;
            return p;
        }
    }
    return NULL;
}

static bool proj_exists(Game* g, uint8_t type) {
    for(int i = 0; i < MAX_PR; i++)
        if(g->pr[i].active && g->pr[i].type == type) return true;
    return false;
}

static void spawn_enemy(Game* g, uint8_t type, int tx, int ty) {
    for(int i = 0; i < MAX_EN; i++) {
        Enemy* e = &g->en[i];
        if(e->active) continue;
        memset(e, 0, sizeof(*e));
        e->type = type;
        e->x = tx * TILE;
        e->y = ty * TILE;
        int size = type == EnBoss ? 16 : 8;
        /* si la casilla esta ocupada busca una libre cerca */
        if(type != EnKeese && type != EnOldMan && !box_free(g, e->x, e->y, size, false)) {
            for(int r = 1; r < 8; r++) {
                bool found = false;
                for(int dy = -r; dy <= r && !found; dy++)
                    for(int dx = -r; dx <= r && !found; dx++) {
                        int nx = (tx + dx) * TILE, ny = (ty + dy) * TILE;
                        if(box_free(g, nx, ny, size, false)) {
                            e->x = nx;
                            e->y = ny;
                            found = true;
                        }
                    }
                if(found) break;
            }
        }
        e->dir = rnd(g) % 4;
        e->timer = 20 + rnd(g) % 40;
        e->active = 1;
        switch(type) {
        case EnStalfos: e->hp = 2; break;
        case EnBoss: e->hp = 6; e->timer = 60; break;
        default: e->hp = 1; break;
        }
        return;
    }
}

static bool hostile(const Enemy* e) {
    return e->active && e->type != EnOldMan;
}

/* ------------------------------------------------------------------ */
/* Pantallas                                                           */
/* ------------------------------------------------------------------ */
static void load_screen(Game* g, uint8_t s) {
    g->screen = s;
    for(int y = 0; y < MAP_H; y++) {
        memcpy(g->tiles[y], maps[s][y], MAP_W);
        if(g->opened[s])
            for(int x = 0; x < MAP_W; x++)
                if(g->tiles[y][x] == 'L' || g->tiles[y][x] == 'X') g->tiles[y][x] = '.';
    }
    memset(g->en, 0, sizeof(g->en));
    memset(g->pr, 0, sizeof(g->pr));
    memset(g->pk, 0, sizeof(g->pk));
    g->msg_t = 0;

    bool in_dungeon = s >= SCR_DUNGEON;
    if(!(in_dungeon && g->cleared[s])) {
        for(int i = 0; i < 4; i++) {
            const Spawn* sp = &spawns[s][i];
            if(sp->type == EnNone) break;
            spawn_enemy(g, sp->type, sp->tx, sp->ty);
        }
    }

    if(s == SCR_CAVE) {
        if(!g->has_sword) {
            add_pickup(g, PkSword, 60, 26, true);
            show_msg(g, "ES PELIGROSO IR SOLO.", "TOMA ESTO.", 0xFFFF);
        } else {
            show_msg(g, "QUE LA TRIFUERZA", "TE ACOMPANE.", 90);
        }
    } else if(in_dungeon && g->cleared[s] && room_reward[s] && !g->reward_taken[s]) {
        add_pickup(g, room_reward[s], 60, 24, true);
    }
    g->transition = 3;
}

static void change_screen(Game* g, int8_t to, uint8_t from_dir) {
    uint8_t from = g->screen;
    load_screen(g, to);
    bool returning = (from == SCR_CAVE && to < SCR_CAVE) || (from == SCR_DUNGEON && to < SCR_CAVE);
    if(returning) {
        g->px = g->ret_x;
        g->py = g->ret_y;
        g->pdir = DirDown;
        return;
    }
    switch(from_dir) {
    case DirLeft: g->px = PLAY_MAXX; break;
    case DirRight: g->px = 0; break;
    case DirUp: g->py = PLAY_MAXY; break;
    case DirDown: g->py = 0; break;
    }
}

static void new_game(Game* g) {
    uint32_t seed = g->rng;
    NotificationApp* n = g->notif;
    memset(g, 0, sizeof(*g));
    g->rng = seed ? seed : 0x1234567;
    g->notif = n;
    g->running = true;
    g->hp_max = 6;
    g->hp = 6;
    g->bitem = -1;
    g->last_dir = -1;
    g->state = StPlay;
    load_screen(g, SCR_START);
    g->px = 60;
    g->py = 32;
    g->pdir = DirUp;
    show_msg(g, "Entra en la cueva", "de arriba", 90);
}

static void continue_game(Game* g) {
    g->hp = g->hp_max;
    g->state = StPlay;
    g->invuln = 30;
    g->attack = 0;
    g->kb_t = 0;
    memset(g->held, 0, sizeof(g->held));
    g->last_dir = -1;
    load_screen(g, SCR_START);
    g->px = 60;
    g->py = 32;
    g->pdir = DirUp;
}

/* ------------------------------------------------------------------ */
/* Acciones                                                            */
/* ------------------------------------------------------------------ */
static void damage_player(Game* g, int amount, int sx, int sy) {
    if(g->invuln || g->state != StPlay) return;
    g->hp -= amount;
    g->invuln = 40;
    int dx = (g->px + 4) - sx, dy = (g->py + 4) - sy;
    g->kb_x = 0;
    g->kb_y = 0;
    if(abs(dx) > abs(dy))
        g->kb_x = dx > 0 ? 2 : -2;
    else
        g->kb_y = dy > 0 ? 2 : -2;
    g->kb_t = 6;
    g->attack = 0;
    notification_message(g->notif, &sequence_single_vibro);
    if(g->hp <= 0) {
        g->hp = 0;
        g->state = StGameOver;
        g->menu_sel = 0;
    }
}

static void kill_enemy(Game* g, Enemy* e) {
    e->active = 0;
    if(e->type == EnBoss) {
        add_pickup(g, PkHeartCont, e->x, e->y + 4, true);
        notification_message(g->notif, &sequence_success);
        return;
    }
    uint32_t r = rnd(g) % 10;
    uint8_t drop = PkNone;
    if(r < 3)
        drop = PkRupee;
    else if(r == 3)
        drop = PkRupee5;
    else if(r < 6)
        drop = PkHeart;
    else if(r == 6 && g->has_bombs)
        drop = PkBombs;
    if(drop) add_pickup(g, drop, e->x, e->y, false);
}

static void hit_enemy(Game* g, Enemy* e, int dmg, int sx, int sy) {
    if(!hostile(e) || e->hurt) return;
    e->hp -= dmg;
    e->hurt = 14;
    e->stun = 0;
    if(e->hp <= 0) {
        kill_enemy(g, e);
        return;
    }
    if(e->type == EnBoss) return;
    int size = enemy_size(e);
    int dx = (e->x + size / 2) - sx, dy = (e->y + size / 2) - sy;
    int kx = 0, ky = 0;
    if(abs(dx) > abs(dy))
        kx = dx > 0 ? 1 : -1;
    else
        ky = dy > 0 ? 1 : -1;
    for(int i = 0; i < 8; i++) {
        if(!box_free(g, e->x + kx, e->y + ky, size, false)) break;
        e->x += kx;
        e->y += ky;
    }
}

static void sword_rect(Game* g, int* x, int* y, int* w, int* h) {
    switch(g->pdir) {
    case DirUp: *x = g->px + 3; *y = g->py - 7; *w = 2; *h = 8; break;
    case DirDown: *x = g->px + 3; *y = g->py + 7; *w = 2; *h = 8; break;
    case DirLeft: *x = g->px - 7; *y = g->py + 4; *w = 8; *h = 2; break;
    default: *x = g->px + 7; *y = g->py + 4; *w = 8; *h = 2; break;
    }
}

static void do_attack(Game* g) {
    if(!g->has_sword) {
        show_msg(g, "No tienes espada", NULL, 45);
        return;
    }
    if(g->attack || g->kb_t) return;
    g->attack = 10;
    if(g->hp == g->hp_max && !proj_exists(g, PrBeam)) {
        int dx, dy;
        dir_vec(g->pdir, &dx, &dy);
        Proj* b = add_proj(g, PrBeam, g->px + 2 + dx * 6, g->py + 2 + dy * 6, dx * 48, dy * 48, 60);
        if(b) b->aux = g->pdir;
    }
}

static void do_select(Game* g) {
    bool owned[BItemCount] = {g->has_bombs, g->has_boomerang};
    for(int i = 1; i <= BItemCount; i++) {
        int c = (g->bitem + i + BItemCount) % BItemCount;
        if(owned[c]) {
            g->bitem = c;
            show_msg(g, c == BItemBomb ? "B: Bombas" : "B: Bumeran", NULL, 30);
            return;
        }
    }
    show_msg(g, "No tienes objetos B", NULL, 40);
}

static void use_b(Game* g) {
    int dx, dy;
    dir_vec(g->pdir, &dx, &dy);
    if(g->bitem == BItemBomb) {
        if(g->bombs == 0) {
            show_msg(g, "Sin bombas", NULL, 30);
            return;
        }
        if(proj_exists(g, PrBomb) || proj_exists(g, PrBlast)) return;
        g->bombs--;
        add_proj(g, PrBomb, g->px + dx * 8, g->py + dy * 8, 0, 0, 45);
    } else if(g->bitem == BItemBoomerang) {
        if(proj_exists(g, PrBoomerang)) return;
        add_proj(g, PrBoomerang, g->px + 2, g->py + 2, dx * 48, dy * 48, 14);
    } else {
        show_msg(g, "Sin objeto B", "OK x2 = Select", 40);
    }
}

static void open_walls(Game* g) {
    bool any = false;
    for(int y = 0; y < MAP_H; y++)
        for(int x = 0; x < MAP_W; x++)
            if(g->tiles[y][x] == 'X' || g->tiles[y][x] == 'L') {
                g->tiles[y][x] = '.';
                any = true;
            }
    if(any) {
        g->opened[g->screen] = true;
        notification_message(g->notif, &sequence_success);
    }
}

static void try_unlock(Game* g, int x, int y) {
    int pts[4][2] = {{x + 1, y + 1}, {x + 6, y + 1}, {x + 1, y + 6}, {x + 6, y + 6}};
    for(int i = 0; i < 4; i++) {
        if(tile_at(g, pts[i][0], pts[i][1]) == 'L') {
            if(g->keys > 0) {
                g->keys--;
                for(int ty = 0; ty < MAP_H; ty++)
                    for(int tx = 0; tx < MAP_W; tx++)
                        if(g->tiles[ty][tx] == 'L') g->tiles[ty][tx] = '.';
                g->opened[g->screen] = true;
                notification_message(g->notif, &sequence_success);
            } else if(!g->msg_t) {
                show_msg(g, "Necesitas una llave", NULL, 45);
            }
            return;
        }
    }
}

static bool player_try(Game* g, int dx, int dy) {
    if(box_free(g, g->px + dx, g->py + dy, 8, true)) {
        g->px += dx;
        g->py += dy;
        return true;
    }
    try_unlock(g, g->px + dx, g->py + dy);
    /* ayuda en esquinas: desliza hacia el hueco */
    for(int o = 1; o <= 4; o++) {
        if(dx) {
            if(box_free(g, g->px + dx, g->py - o, 8, true) && box_free(g, g->px, g->py - 1, 8, true)) {
                g->py--;
                return true;
            }
            if(box_free(g, g->px + dx, g->py + o, 8, true) && box_free(g, g->px, g->py + 1, 8, true)) {
                g->py++;
                return true;
            }
        } else {
            if(box_free(g, g->px - o, g->py + dy, 8, true) && box_free(g, g->px - 1, g->py, 8, true)) {
                g->px--;
                return true;
            }
            if(box_free(g, g->px + o, g->py + dy, 8, true) && box_free(g, g->px + 1, g->py, 8, true)) {
                g->px++;
                return true;
            }
        }
    }
    return false;
}

static void collect(Game* g, Pickup* p) {
    p->active = 0;
    if(p->permanent) g->reward_taken[g->screen] = true;
    switch(p->type) {
    case PkRupee: g->rupees = MIN(g->rupees + 1, 255); break;
    case PkRupee5: g->rupees = MIN(g->rupees + 5, 255); break;
    case PkHeart: g->hp = MIN(g->hp + 2, g->hp_max); break;
    case PkBombs: g->bombs = MIN(g->bombs + 4, 8); break;
    case PkKey:
        g->keys++;
        show_msg(g, "Has conseguido", "una LLAVE", 60);
        break;
    case PkSword:
        g->has_sword = true;
        show_msg(g, "Has conseguido", "la ESPADA! (OK)", 90);
        notification_message(g->notif, &sequence_success);
        break;
    case PkBoomerang:
        g->has_boomerang = true;
        if(g->bitem < 0) g->bitem = BItemBoomerang;
        show_msg(g, "Has conseguido el", "BUMERAN! (Atras)", 90);
        notification_message(g->notif, &sequence_success);
        break;
    case PkBombPack:
        g->has_bombs = true;
        g->bombs = MIN(g->bombs + 4, 8);
        if(g->bitem < 0) g->bitem = BItemBomb;
        show_msg(g, "Has conseguido", "BOMBAS! OKx2=Select", 90);
        notification_message(g->notif, &sequence_success);
        break;
    case PkHeartCont:
        g->hp_max = MIN(g->hp_max + 2, 16);
        g->hp = g->hp_max;
        show_msg(g, "Contenedor de", "corazon!", 60);
        notification_message(g->notif, &sequence_success);
        break;
    case PkTriforce:
        g->has_triforce = true;
        g->state = StWin;
        notification_message(g->notif, &sequence_success);
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Actualizacion                                                       */
/* ------------------------------------------------------------------ */
static void update_enemy(Game* g, Enemy* e) {
    if(e->hurt) e->hurt--;
    if(e->stun) {
        e->stun--;
        return;
    }
    int size = enemy_size(e);
    switch(e->type) {
    case EnOctorok:
    case EnStalfos: {
        bool moved = false;
        if(g->frame % 2 == 0) {
            int dx, dy;
            dir_vec(e->dir, &dx, &dy);
            if(box_free(g, e->x + dx, e->y + dy, 8, false)) {
                e->x += dx;
                e->y += dy;
                moved = true;
            }
        } else
            moved = true;
        if(e->timer) e->timer--;
        if(!moved || e->timer == 0) {
            e->dir = rnd(g) % 4;
            e->timer = 30 + rnd(g) % 60;
        }
        if(e->type == EnOctorok && rnd(g) % 110 == 0) {
            int dx, dy;
            dir_vec(e->dir, &dx, &dy);
            Proj* p = add_proj(g, PrRock, e->x + 2, e->y + 2, dx * 32, dy * 32, 90);
            if(p) p->aux = e->dir;
        }
        break;
    }
    case EnTektite:
        if(e->aux) {
            if(box_free(g, e->x + e->vx, e->y + e->vy, 8, false)) {
                e->x += e->vx;
                e->y += e->vy;
            } else {
                e->aux = 1;
            }
            e->aux--;
            if(!e->aux) e->timer = 20 + rnd(g) % 40;
        } else if(e->timer) {
            e->timer--;
        } else {
            e->vx = (rnd(g) % 2) ? 1 : -1;
            e->vy = (rnd(g) % 2) ? 1 : -1;
            e->aux = 10 + rnd(g) % 8;
        }
        break;
    case EnKeese:
        if(e->timer) e->timer--;
        if(e->timer == 0) {
            e->vx = (int8_t)(rnd(g) % 3) - 1;
            e->vy = (int8_t)(rnd(g) % 3) - 1;
            e->timer = 15 + rnd(g) % 30;
        }
        if(g->frame % 2) {
            e->x += e->vx;
            e->y += e->vy;
            if(e->x < 8 || e->x > PLAY_MAXX - 8) e->vx = -e->vx;
            if(e->y < 8 || e->y > PLAY_MAXY - 8) e->vy = -e->vy;
            e->x = CLAMP(e->x, PLAY_MAXX - 8, 8);
            e->y = CLAMP(e->y, PLAY_MAXY - 8, 8);
        }
        break;
    case EnBoss:
        if(g->frame % 3 == 0) {
            if(e->dir == DirLeft) {
                e->x--;
                if(e->x <= 84) e->dir = DirRight;
            } else {
                e->x++;
                if(e->x >= 104) e->dir = DirLeft;
            }
        }
        if(e->timer) e->timer--;
        if(e->timer == 0) {
            int sx = e->x + 2, sy = e->y + 4;
            int dx = (g->px + 4) - sx, dy = (g->py + 4) - sy;
            int len = MAX(abs(dx), abs(dy));
            if(len == 0) len = 1;
            int vx = dx * 24 / len, vy = dy * 24 / len;
            for(int k = -1; k <= 1; k++) add_proj(g, PrFire, sx, sy, vx, vy + k * 10, 120);
            e->timer = 60 + rnd(g) % 30;
        }
        break;
    default: break;
    }
    if(hostile(e) && overlap(g->px + 1, g->py + 1, 6, 6, e->x, e->y, size, size)) {
        damage_player(g, e->type == EnBoss ? 2 : 1, e->x + size / 2, e->y + size / 2);
    }
}

static void update_proj(Game* g, Proj* p) {
    int x = p->x / 16, y = p->y / 16;
    switch(p->type) {
    case PrRock:
    case PrFire:
    case PrBeam: {
        p->x += p->vx;
        p->y += p->vy;
        x = p->x / 16;
        y = p->y / 16;
        int s = p->type == PrBeam ? 4 : 4;
        bool oob = x < -4 || y < -4 || x > MAP_W * TILE || y > MAP_H * TILE;
        char t = tile_at(g, x + s / 2, y + s / 2);
        if(oob || (p->type != PrFire && t && tile_solid(t)) || --p->timer == 0) {
            p->active = 0;
            return;
        }
        if(p->type == PrBeam) {
            for(int i = 0; i < MAX_EN; i++) {
                Enemy* e = &g->en[i];
                int es = enemy_size(e);
                if(hostile(e) && overlap(x, y, s, s, e->x, e->y, es, es)) {
                    hit_enemy(g, e, 1, x, y);
                    p->active = 0;
                    return;
                }
            }
        } else if(overlap(x, y, s, s, g->px + 1, g->py + 1, 6, 6)) {
            /* el escudo bloquea las rocas si Link mira hacia ellas */
            bool blocked = false;
            if(p->type == PrRock && !g->attack) {
                uint8_t d = p->aux;
                blocked = (d == DirDown && g->pdir == DirUp) || (d == DirUp && g->pdir == DirDown) ||
                          (d == DirLeft && g->pdir == DirRight) ||
                          (d == DirRight && g->pdir == DirLeft);
            }
            if(!blocked) damage_player(g, p->type == PrFire ? 2 : 1, x, y);
            p->active = 0;
        }
        break;
    }
    case PrBoomerang: {
        if(p->aux == 0) {
            p->x += p->vx;
            p->y += p->vy;
            x = p->x / 16;
            y = p->y / 16;
            char t = tile_at(g, x + 2, y + 2);
            if(--p->timer == 0 || t == 0 || tile_solid(t)) p->aux = 1;
        } else {
            int tx = (g->px + 2) * 16, ty = (g->py + 2) * 16;
            int dx = tx - p->x, dy = ty - p->y;
            int len = MAX(abs(dx), abs(dy));
            if(len < 48) {
                p->active = 0;
                return;
            }
            p->x += dx * 48 / len;
            p->y += dy * 48 / len;
            x = p->x / 16;
            y = p->y / 16;
        }
        for(int i = 0; i < MAX_EN; i++) {
            Enemy* e = &g->en[i];
            int es = enemy_size(e);
            if(hostile(e) && overlap(x, y, 4, 4, e->x, e->y, es, es)) {
                if(e->type == EnKeese)
                    hit_enemy(g, e, 1, x, y);
                else if(e->type != EnBoss)
                    e->stun = 90;
                p->aux = 1;
            }
        }
        for(int i = 0; i < MAX_PK; i++) {
            Pickup* k = &g->pk[i];
            if(k->active && !k->permanent && overlap(x, y, 4, 4, k->x, k->y, 8, 8)) collect(g, k);
        }
        break;
    }
    case PrBomb:
        if(--p->timer == 0) {
            p->type = PrBlast;
            p->timer = 12;
            p->aux = 0;
            notification_message(g->notif, &sequence_single_vibro);
        }
        break;
    case PrBlast:
        if(p->aux == 0) {
            p->aux = 1;
            int cx = x + 4, cy = y + 4;
            for(int i = 0; i < MAX_EN; i++) {
                Enemy* e = &g->en[i];
                int es = enemy_size(e);
                if(hostile(e) && overlap(cx - 14, cy - 14, 28, 28, e->x, e->y, es, es))
                    hit_enemy(g, e, 2, cx, cy);
            }
            for(int ty = 0; ty < MAP_H; ty++)
                for(int tx = 0; tx < MAP_W; tx++)
                    if(g->tiles[ty][tx] == 'X' && abs(tx * 8 + 4 - cx) <= 16 &&
                       abs(ty * 8 + 4 - cy) <= 16) {
                        open_walls(g);
                        ty = MAP_H;
                        break;
                    }
        }
        if(--p->timer == 0) p->active = 0;
        break;
    }
}

static void update_play(Game* g) {
    g->frame++;
    if(g->transition) {
        g->transition--;
        return;
    }
    if(g->msg_t && g->msg_t != 0xFFFF) g->msg_t--;
    if(g->invuln) g->invuln--;

    uint32_t now = furi_get_tick();
    if(g->back_pending && now - g->back_tick >= furi_ms_to_ticks(DOUBLE_MS)) {
        g->back_pending = false;
        use_b(g);
    }

    /* movimiento */
    if(g->kb_t) {
        g->kb_t--;
        if(box_free(g, g->px + g->kb_x, g->py + g->kb_y, 8, false)) {
            g->px += g->kb_x;
            g->py += g->kb_y;
        }
    } else if(g->attack) {
        g->attack--;
    } else {
        int8_t d = -1;
        if(g->last_dir >= 0 && g->held[g->last_dir])
            d = g->last_dir;
        else
            for(int i = 0; i < 4; i++)
                if(g->held[i]) d = i;
        if(d >= 0) {
            g->pdir = d;
            int dx, dy;
            dir_vec(d, &dx, &dy);
            if(player_try(g, dx, dy)) g->anim++;
        }
    }

    /* cambio de pantalla por los bordes */
    const Links* l = &neighbors[g->screen];
    if(g->px < 0 && l->left >= 0) {
        change_screen(g, l->left, DirLeft);
        return;
    }
    if(g->px > PLAY_MAXX && l->right >= 0) {
        change_screen(g, l->right, DirRight);
        return;
    }
    if(g->py < 0 && l->up >= 0) {
        change_screen(g, l->up, DirUp);
        return;
    }
    if(g->py > PLAY_MAXY && l->down >= 0) {
        change_screen(g, l->down, DirDown);
        return;
    }
    g->px = CLAMP(g->px, PLAY_MAXX, 0);
    g->py = CLAMP(g->py, PLAY_MAXY, 0);

    /* entradas de cueva / mazmorra */
    char t = tile_at(g, g->px + 4, g->py + 4);
    if(t == 'C' || t == 'D') {
        g->ret_x = ((g->px + 4) / TILE) * TILE;
        g->ret_y = ((g->py + 4) / TILE) * TILE + TILE;
        load_screen(g, t == 'C' ? SCR_CAVE : SCR_DUNGEON);
        g->px = 60;
        g->py = PLAY_MAXY;
        g->pdir = DirUp;
        return;
    }

    /* espada */
    if(g->attack > 2) {
        int sx, sy, sw, sh;
        sword_rect(g, &sx, &sy, &sw, &sh);
        for(int i = 0; i < MAX_EN; i++) {
            Enemy* e = &g->en[i];
            int es = enemy_size(e);
            if(hostile(e) && overlap(sx, sy, sw, sh, e->x, e->y, es, es))
                hit_enemy(g, e, 1, g->px + 4, g->py + 4);
        }
    }

    for(int i = 0; i < MAX_EN && g->state == StPlay; i++)
        if(g->en[i].active) update_enemy(g, &g->en[i]);
    for(int i = 0; i < MAX_PR && g->state == StPlay; i++)
        if(g->pr[i].active) update_proj(g, &g->pr[i]);

    for(int i = 0; i < MAX_PK && g->state == StPlay; i++) {
        Pickup* p = &g->pk[i];
        if(!p->active) continue;
        if(!p->permanent && --p->timer == 0) {
            p->active = 0;
            continue;
        }
        if(overlap(g->px + 1, g->py + 1, 6, 6, p->x, p->y, 8, 8)) collect(g, p);
    }

    /* sala de la mazmorra limpia */
    if(g->screen >= SCR_DUNGEON && !g->cleared[g->screen]) {
        bool alive = false;
        for(int i = 0; i < MAX_EN; i++)
            if(hostile(&g->en[i])) alive = true;
        if(!alive) {
            g->cleared[g->screen] = true;
            if(room_reward[g->screen] && !g->reward_taken[g->screen])
                add_pickup(g, room_reward[g->screen], 60, 24, true);
            notification_message(g->notif, &sequence_success);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Entrada                                                             */
/* ------------------------------------------------------------------ */
static int8_t key_to_dir(InputKey k) {
    switch(k) {
    case InputKeyDown: return DirDown;
    case InputKeyUp: return DirUp;
    case InputKeyLeft: return DirLeft;
    case InputKeyRight: return DirRight;
    default: return -1;
    }
}

static void handle_input(Game* g, InputEvent* ev) {
    if(ev->key == InputKeyBack && ev->type == InputTypeLong) {
        g->running = false;
        return;
    }
    uint32_t now = furi_get_tick();
    int8_t d = key_to_dir(ev->key);

    switch(g->state) {
    case StTitle:
        if(ev->key == InputKeyOk && ev->type == InputTypeShort) new_game(g);
        if(ev->key == InputKeyBack && ev->type == InputTypeShort) g->running = false;
        break;

    case StPlay:
        if(d >= 0) {
            if(ev->type == InputTypePress) {
                g->held[d] = true;
                g->last_dir = d;
            } else if(ev->type == InputTypeRelease) {
                g->held[d] = false;
            }
        } else if(ev->key == InputKeyOk && ev->type == InputTypePress) {
            if(g->ok_tick && now - g->ok_tick < furi_ms_to_ticks(DOUBLE_MS)) {
                g->ok_tick = 0;
                do_select(g); /* SELECT */
            } else {
                g->ok_tick = now;
                do_attack(g); /* A */
            }
        } else if(ev->key == InputKeyBack && ev->type == InputTypeShort) {
            if(g->back_pending && now - g->back_tick < furi_ms_to_ticks(DOUBLE_MS)) {
                g->back_pending = false;
                g->state = StPause; /* START */
                g->menu_sel = 0;
                memset(g->held, 0, sizeof(g->held));
            } else {
                g->back_pending = true; /* B (se ejecuta si no llega un 2o click) */
                g->back_tick = now;
            }
        }
        break;

    case StPause:
        if(ev->type != InputTypeShort && ev->type != InputTypeRepeat) break;
        if(ev->key == InputKeyUp || ev->key == InputKeyDown)
            g->menu_sel ^= 1;
        else if(ev->key == InputKeyLeft || ev->key == InputKeyRight)
            do_select(g);
        else if(ev->key == InputKeyOk) {
            if(g->menu_sel == 0)
                g->state = StPlay;
            else
                g->running = false;
        } else if(ev->key == InputKeyBack)
            g->state = StPlay;
        if(g->state == StPlay) {
            g->msg_t = g->screen == SCR_CAVE && !g->has_sword ? 0xFFFF : 0;
            g->ok_tick = 0;
        }
        break;

    case StGameOver:
        if(ev->type != InputTypeShort) break;
        if(ev->key == InputKeyUp || ev->key == InputKeyDown) g->menu_sel ^= 1;
        if(ev->key == InputKeyOk) {
            if(g->menu_sel == 0)
                continue_game(g);
            else
                g->running = false;
        }
        break;

    case StWin:
        if(ev->key == InputKeyOk && ev->type == InputTypeShort) g->state = StTitle;
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Dibujo                                                              */
/* ------------------------------------------------------------------ */
#define XBM(c, x, y, name) canvas_draw_xbm(c, x, y, SPR_##name##_W, SPR_##name##_H, spr_##name)

static void draw_pickup_icon(Canvas* c, uint8_t type, int x, int y) {
    switch(type) {
    case PkRupee:
    case PkRupee5: XBM(c, x, y, RUPEE); break;
    case PkHeart: XBM(c, x, y + 1, HEART_FULL); break;
    case PkBombs:
    case PkBombPack: XBM(c, x, y, BOMB); break;
    case PkKey: XBM(c, x, y, KEY); break;
    case PkSword: XBM(c, x, y, SWORD); break;
    case PkBoomerang: XBM(c, x, y, BOOMERANG); break;
    case PkHeartCont: XBM(c, x, y, HEART_BIG); break;
    case PkTriforce: XBM(c, x, y, TRIFORCE); break;
    }
}

static void draw_hud(Canvas* c, Game* g) {
    char buf[8];
    canvas_set_font(c, FontSecondary);
    /* objeto B */
    if(g->bitem == BItemBomb)
        XBM(c, 0, 0, BOMB);
    else if(g->bitem == BItemBoomerang)
        XBM(c, 1, 1, BOOMERANG);
    else
        canvas_draw_frame(c, 0, 0, 8, 8);
    XBM(c, 10, 0, RUPEE);
    snprintf(buf, sizeof(buf), "%u", g->rupees);
    canvas_draw_str(c, 17, 7, buf);
    XBM(c, 34, 0, KEY);
    snprintf(buf, sizeof(buf), "%u", g->keys);
    canvas_draw_str(c, 40, 7, buf);
    if(g->has_bombs) {
        XBM(c, 47, 0, BOMB);
        snprintf(buf, sizeof(buf), "%u", g->bombs);
        canvas_draw_str(c, 55, 7, buf);
    }
    int hearts = g->hp_max / 2;
    for(int i = 0; i < hearts; i++) {
        int hx = 128 - (hearts - i) * 8;
        int v = g->hp - i * 2;
        if(v >= 2)
            XBM(c, hx, 1, HEART_FULL);
        else if(v == 1)
            XBM(c, hx, 1, HEART_HALF);
        else
            XBM(c, hx, 1, HEART_EMPTY);
    }
}

static void draw_world(Canvas* c, Game* g) {
    for(int ty = 0; ty < MAP_H; ty++)
        for(int tx = 0; tx < MAP_W; tx++) {
            int x = tx * TILE, y = HUD_H + ty * TILE;
            switch(g->tiles[ty][tx]) {
            case 'T': XBM(c, x, y, T_TREE); break;
            case '#': XBM(c, x, y, T_ROCK); break;
            case '~':
                if((g->frame / 15) % 2)
                    XBM(c, x, y, T_WATER);
                else
                    XBM(c, x + 1, y, T_WATER);
                break;
            case 'W': XBM(c, x, y, T_WALL); break;
            case 'X': XBM(c, x, y, T_CRACK); break;
            case 'L': XBM(c, x, y, T_LOCK); break;
            case 'F': XBM(c, x, y, T_FIRE); break;
            case 'C':
            case 'D': canvas_draw_box(c, x, y, TILE, TILE); break;
            default: break;
            }
        }
}

static void draw_player(Canvas* c, Game* g) {
    if(g->invuln && (g->frame % 4) < 2) return;
    int x = g->px, y = g->py + HUD_H;
    switch(g->pdir) {
    case DirUp: XBM(c, x, y, LINK_UP); break;
    case DirLeft: XBM(c, x, y, LINK_LEFT); break;
    case DirRight: XBM(c, x, y, LINK_RIGHT); break;
    default: XBM(c, x, y, LINK_DOWN); break;
    }
    if(g->attack > 2) {
        int sx, sy, sw, sh;
        sword_rect(g, &sx, &sy, &sw, &sh);
        canvas_draw_box(c, sx, sy + HUD_H, sw, sh);
        /* guarda de la espada */
        if(sw == 2)
            canvas_draw_line(
                c, sx - 1, sy + HUD_H + (g->pdir == DirUp ? 7 : 0), sx + 2,
                sy + HUD_H + (g->pdir == DirUp ? 7 : 0));
        else
            canvas_draw_line(
                c, sx + (g->pdir == DirLeft ? 7 : 0), sy + HUD_H - 1,
                sx + (g->pdir == DirLeft ? 7 : 0), sy + HUD_H + 2);
    }
}

static void draw_entities(Canvas* c, Game* g) {
    for(int i = 0; i < MAX_PK; i++) {
        Pickup* p = &g->pk[i];
        if(!p->active) continue;
        if(!p->permanent && p->timer < 60 && (g->frame % 4) < 2) continue;
        draw_pickup_icon(c, p->type, p->x, p->y + HUD_H);
    }
    for(int i = 0; i < MAX_EN; i++) {
        Enemy* e = &g->en[i];
        if(!e->active) continue;
        if(e->hurt && (g->frame % 2)) continue;
        int x = e->x, y = e->y + HUD_H;
        switch(e->type) {
        case EnOctorok: XBM(c, x, y, OCTOROK); break;
        case EnTektite: XBM(c, x, y - (e->aux ? 2 : 0), TEKTITE); break;
        case EnKeese: XBM(c, x, y + ((g->frame / 4) % 2), KEESE); break;
        case EnStalfos: XBM(c, x, y, STALFOS); break;
        case EnBoss: XBM(c, x, y, BOSS); break;
        case EnOldMan: XBM(c, x, y, OLDMAN); break;
        }
        if(e->stun && (g->frame % 8) < 4) canvas_draw_dot(c, x + 4, y - 2);
    }
    for(int i = 0; i < MAX_PR; i++) {
        Proj* p = &g->pr[i];
        if(!p->active) continue;
        int x = p->x / 16, y = p->y / 16 + HUD_H;
        switch(p->type) {
        case PrRock: canvas_draw_disc(c, x + 2, y + 2, 2); break;
        case PrFire:
            canvas_draw_circle(c, x + 2, y + 2, 2);
            if(g->frame % 2) canvas_draw_dot(c, x + 2, y + 2);
            break;
        case PrBeam:
            if(p->aux == DirUp || p->aux == DirDown)
                canvas_draw_box(c, x + 1, y - 2, 2, 7);
            else
                canvas_draw_box(c, x - 2, y + 1, 7, 2);
            break;
        case PrBoomerang:
            if((g->frame / 2) % 2)
                canvas_draw_line(c, x, y, x + 4, y + 4);
            else
                canvas_draw_line(c, x + 4, y, x, y + 4);
            break;
        case PrBomb:
            if(p->timer > 12 || (g->frame % 2)) XBM(c, x, y, BOMB);
            break;
        case PrBlast: {
            int r = 16 - p->timer;
            canvas_draw_circle(c, x + 4, y + 4, r);
            if(r > 4) canvas_draw_circle(c, x + 4, y + 4, r - 4);
            break;
        }
        }
    }
}

static void draw_msg(Canvas* c, Game* g) {
    if(!g->msg_t || !g->msg) return;
    int h = g->msg2 ? 19 : 11;
    /* abajo en la cueva o si Link esta arriba, para no tapar la accion */
    int y = (g->screen == SCR_CAVE || g->py < 24) ? 63 - h : HUD_H + 1;
    canvas_set_color(c, ColorWhite);
    canvas_draw_box(c, 2, y, 124, h);
    canvas_set_color(c, ColorBlack);
    canvas_draw_frame(c, 2, y, 124, h);
    canvas_set_font(c, FontSecondary);
    canvas_draw_str_aligned(c, 64, y + 2, AlignCenter, AlignTop, g->msg);
    if(g->msg2) canvas_draw_str_aligned(c, 64, y + 10, AlignCenter, AlignTop, g->msg2);
}

static void draw_title(Canvas* c, Game* g) {
    canvas_draw_frame(c, 0, 0, 128, 64);
    canvas_set_font(c, FontSecondary);
    canvas_draw_str_aligned(c, 64, 4, AlignCenter, AlignTop, "THE");
    canvas_set_font(c, FontPrimary);
    canvas_draw_str_aligned(c, 64, 13, AlignCenter, AlignTop, "LEGEND OF ZELDA");
    XBM(c, 60, 25, TRIFORCE);
    canvas_set_font(c, FontSecondary);
    if((g->frame / 15) % 2) canvas_draw_str_aligned(c, 64, 36, AlignCenter, AlignTop, "Pulsa OK");
    canvas_draw_str_aligned(c, 64, 46, AlignCenter, AlignTop, "OK=A  OKx2=Select");
    canvas_draw_str_aligned(c, 64, 54, AlignCenter, AlignTop, "Atras=B  Atrasx2=Start");
}

static void draw_menu2(Canvas* c, Game* g, int y, const char* a, const char* b) {
    canvas_set_font(c, FontSecondary);
    canvas_draw_str(c, 50, y, a);
    canvas_draw_str(c, 50, y + 10, b);
    canvas_draw_str(c, 42, y + g->menu_sel * 10, ">");
}

static void draw_pause(Canvas* c, Game* g) {
    canvas_set_font(c, FontPrimary);
    canvas_draw_str(c, 2, 10, "PAUSA");
    canvas_set_font(c, FontSecondary);
    canvas_draw_str(c, 2, 21, "Objetos:");
    int x = 2, y = 25;
    if(g->has_sword) XBM(c, x, y, SWORD);
    x += 12;
    if(g->has_bombs) {
        XBM(c, x, y, BOMB);
        if(g->bitem == BItemBomb) canvas_draw_frame(c, x - 2, y - 2, 12, 12);
    }
    x += 12;
    if(g->has_boomerang) {
        XBM(c, x + 1, y + 1, BOOMERANG);
        if(g->bitem == BItemBoomerang) canvas_draw_frame(c, x - 2, y - 2, 12, 12);
    }
    x += 12;
    if(g->has_triforce) XBM(c, x, y, TRIFORCE);
    canvas_draw_str(c, 2, 46, "</> o OKx2 = B");

    /* mapa */
    canvas_draw_str(c, 84, 10, g->screen >= SCR_CAVE ? "Mazmorra" : "Mapa");
    if(g->screen < SCR_CAVE || g->screen == SCR_CAVE) {
        int cur = g->screen == SCR_CAVE ? SCR_START : g->screen;
        for(int i = 0; i < 9; i++) {
            int mx = 86 + (i % 3) * 12, my = 14 + (i / 3) * 8;
            if(i == cur)
                canvas_draw_box(c, mx, my, 11, 7);
            else
                canvas_draw_frame(c, mx, my, 11, 7);
        }
        canvas_draw_dot(c, 86 + 2 * 12 + 5, 14 + 3);
    } else {
        /* 11 13 / 10 12 */
        const int8_t pos[4][2] = {{0, 1}, {0, 0}, {1, 1}, {1, 0}};
        for(int r = 0; r < 4; r++) {
            int mx = 92 + pos[r][0] * 14, my = 14 + pos[r][1] * 10;
            if(SCR_DUNGEON + r == g->screen)
                canvas_draw_box(c, mx, my, 13, 9);
            else
                canvas_draw_frame(c, mx, my, 13, 9);
        }
    }
    draw_menu2(c, g, 47, "Continuar", "Salir");
}

static void draw_callback(Canvas* c, void* ctx) {
    Game* g = ctx;
    canvas_clear(c);
    canvas_set_color(c, ColorBlack);
    switch(g->state) {
    case StTitle: draw_title(c, g); break;
    case StPlay:
        draw_hud(c, g);
        if(g->transition) break;
        draw_world(c, g);
        draw_entities(c, g);
        draw_player(c, g);
        draw_msg(c, g);
        break;
    case StPause: draw_pause(c, g); break;
    case StGameOver:
        canvas_set_font(c, FontPrimary);
        canvas_draw_str_aligned(c, 64, 12, AlignCenter, AlignTop, "GAME OVER");
        draw_menu2(c, g, 38, "Continuar", "Salir");
        break;
    case StWin:
        XBM(c, 60, 4, TRIFORCE);
        canvas_set_font(c, FontPrimary);
        canvas_draw_str_aligned(c, 64, 16, AlignCenter, AlignTop, "ENHORABUENA!");
        canvas_set_font(c, FontSecondary);
        canvas_draw_str_aligned(c, 64, 30, AlignCenter, AlignTop, "Has recuperado un");
        canvas_draw_str_aligned(c, 64, 39, AlignCenter, AlignTop, "fragmento de la Trifuerza");
        canvas_draw_str_aligned(c, 64, 52, AlignCenter, AlignTop, "OK para volver");
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Main                                                                */
/* ------------------------------------------------------------------ */
typedef struct {
    Game* game;
    FuriMutex* mutex;
} DrawCtx;

static DrawCtx draw_ctx;

static void locked_draw(Canvas* c, void* ctx) {
    DrawCtx* d = ctx;
    if(furi_mutex_acquire(d->mutex, 25) != FuriStatusOk) return;
    draw_callback(c, d->game);
    furi_mutex_release(d->mutex);
}

static void input_callback(InputEvent* ev, void* ctx) {
    FuriMessageQueue* q = ctx;
    furi_message_queue_put(q, ev, 0);
}

int32_t zelda_app(void* p) {
    UNUSED(p);
    Game* g = malloc(sizeof(Game));
    memset(g, 0, sizeof(Game));
    g->rng = furi_hal_random_get() | 1;
    g->running = true;
    g->state = StTitle;
    g->notif = furi_record_open(RECORD_NOTIFICATION);

    FuriMutex* mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    FuriMessageQueue* queue = furi_message_queue_alloc(16, sizeof(InputEvent));
    draw_ctx.game = g;
    draw_ctx.mutex = mutex;

    ViewPort* vp = view_port_alloc();
    view_port_draw_callback_set(vp, locked_draw, &draw_ctx);
    view_port_input_callback_set(vp, input_callback, queue);
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, vp, GuiLayerFullscreen);

    InputEvent ev;
    while(g->running) {
        uint32_t start = furi_get_tick();
        furi_mutex_acquire(mutex, FuriWaitForever);
        while(furi_message_queue_get(queue, &ev, 0) == FuriStatusOk) handle_input(g, &ev);
        if(g->state == StPlay)
            update_play(g);
        else
            g->frame++;
        furi_mutex_release(mutex);
        view_port_update(vp);
        uint32_t spent = furi_get_tick() - start;
        uint32_t frame = furi_ms_to_ticks(FRAME_MS);
        if(spent < frame) furi_delay_tick(frame - spent);
    }

    gui_remove_view_port(gui, vp);
    view_port_free(vp);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_NOTIFICATION);
    furi_message_queue_free(queue);
    furi_mutex_free(mutex);
    free(g);
    return 0;
}
