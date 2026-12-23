// Car parts and paint in GTA VI 01.002.001.
// The game keeps every part, colour and preset as entries in sorted tables, each named by a 32-bit id (a token here).
// What fits a car is looked up in those tables. Changing something goes through the game's own two functions: put this
// token on, take this token off.
// The tables have tens of thousands of entries, and the app reads the game's memory 4 KB at a time through the kernel.
// So the looking up runs in the game (cave.c ops 5 to 7) and only what it found comes back. (0.3.0 read the tables from
// here: on the console the Workshop never got past "Looking at your car".)
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "game.h"
#include "tune.h"

// natives (handlers)
#define N_FIT         0x7193a60ull   // (vehicle, token)
#define N_TAKE_OFF    0x71a0790ull   // (vehicle, token)
#define N_REPAIR      0x7195430ull   // (vehicle)
#define N_WASH        0x7191510ull   // (vehicle)
#define N_STYLE       0x71b2df0ull   // (vehicle, kit)
#define N_INVINCIBLE  0x6f63a70ull   // (vehicle, on)
#define N_TEXT_READY  0x7110690ull   // (text file, 0) -> loaded?
#define N_TEXT_LOAD   0x71104a0ull   // (text file, 0)
#define TEXT_FILE     0x990cafbcull  // the names of car parts
// ordinary functions, through the cave
#define F_CAR_DATA    0xa9cb50ull    // (handle) -> customization data
#define F_LABEL       0x3d1dc90ull   // (language *, label) -> text
// tables: a pointer to {.., +0x14 count, +0x18 offsets from *D_BASE}
#define D_BASE        0xea7dac0ull
#define D_PARTS       0xd065280ull
#define D_PAINTS      0xd065210ull
#define D_KITS        0xd065208ull   // which parts a car model takes
#define D_PRESETS     0xe0ecdd8ull
#define D_LABELS      0xe0edb10ull   // a part's label -> its text's label
// what an entry is
#define V_PART        0xa515b30ull
#define V_PAINT       0xa515be0ull
#define V_KIT         0xa516330ull
#define V_PRESET      0xa5167a0ull

const struct part_cat PART_CATS[] = {
#include "partcats.h"
};
_Static_assert(sizeof PART_CATS / sizeof *PART_CATS == NPART_CATS, "partcats.h");
static const uint32_t ZONE_PAINT[5] = {0xfdb508cb, 0x96853611, 0x5a3d8325, 0xe2a9482f, 0xca4430c4};   // the colour, and
static const uint32_t ZONE_COAT[5] = {0xace68306, 0x7f520968, 0x05271c29, 0x68dbe4f2, 0x69d2023b};    // the coat over it
static const uint32_t FAMILIES[14] = {0x2a13d29a, 0x8372a35f, 0x890b94b9, 0x875a01c9, 0x9872324c, 0x8dd3e414, 0x456ebf8c,
                                      0x3cc8e1de, 0x982c418f, 0x4d12dee9, 0x55cea188, 0x8a5573ea, 0x9ed95524, 0xb54a6d61};

struct tune T;

// ---- looking things up, in the game ----
struct item { uint32_t token, cat, label, extra; uint64_t flags; };      // cave.c's struct part; cat 0: no such part
struct paint { uint32_t id, rgb; uint8_t family, shade; };
#define WORK 0x4000                        // our block of the game's heap (cave.c says what's in it)
#define JOB_S 25                           // no workshop job takes longer,
#define APPLY_S 40                         // and no complete set of parts
static uint64_t g_work;
static struct item *g_items; static int g_nitems, g_room;        // every part met so far, by token
static struct paint g_paints[COLORS_MAX]; static int g_npaints;
static int g_known_pid, g_colors_ready;    // the game all of this is from
static double g_late;

static int late(void) { return stopped() || phone_now() > g_late; }
static uint32_t u32(const uint8_t *b, int at) { uint32_t v; memcpy(&v, b + at, 4); return v; }
static uint64_t u64(const uint8_t *b, int at) { uint64_t v; memcpy(&v, b + at, 8); return v; }
static int by_u32(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : x > y; }
static int is_paint(uint32_t cat) { for (int i = 0; i < 5; i++) if (cat == ZONE_PAINT[i] || cat == ZONE_COAT[i]) return 1; return 0; }
static const struct item *seen(uint32_t token) { return g_nitems ? bsearch(&token, g_items, g_nitems, sizeof *g_items, by_u32) : NULL; }
static const struct item *item(uint32_t token) { const struct item *i = seen(token); return i && i->cat ? i : NULL; }
static const struct paint *paint(uint32_t id) { return g_npaints ? bsearch(&id, g_paints, g_npaints, sizeof *g_paints, by_u32) : NULL; }

static void remember(const struct item *it, int n) {
    int old = g_nitems;
    if (g_nitems + n > g_room) {
        int room = (g_nitems + n) * 2; struct item *p = realloc(g_items, (size_t)room * sizeof *p);
        if (!p) return;
        g_items = p; g_room = room;
    }
    for (int i = 0; i < n; i++) if (it[i].token && !(old && bsearch(&it[i].token, g_items, old, sizeof *g_items, by_u32))) g_items[g_nitems++] = it[i];
    if (g_nitems != old) qsort(g_items, g_nitems, sizeof *g_items, by_u32);
}
// The block's first part: which kinds are paint, which are wheels, which to look for.
static int kinds(const uint32_t *want, int n) {
    uint32_t k[32] = {0}; int w = 10;
    memcpy(k, ZONE_PAINT, 20); memcpy(k + 5, ZONE_COAT, 20);
    for (int i = 0; i < NPART_CATS && w < 20; i++) if (PART_CATS[i].wide) k[w++] = PART_CATS[i].hash;
    if (n) memcpy(k + 20, want, (size_t)n * 4);
    return phone_game_write(g_work, k, sizeof k) != PHONE_GAME_OK;
}
// Get to know these parts. 0: done (the ones the game doesn't have are remembered as such).
static int need(const uint32_t *token, int n) {
    static uint32_t ask[256]; static struct item got[256];
    for (int i = 0; i < n; ) {
        int k = 0; uint64_t r[3];
        for (; i < n && k < 256; i++) {
            int twice = 0;
            if (!token[i] || seen(token[i])) continue;
            for (int q = 0; q < k; q++) twice |= ask[q] == token[i];
            if (!twice) ask[k++] = token[i];
        }
        if (!k) break;
        uint64_t a[6] = {7, D_PARTS, D_BASE, V_PART, g_work, (uint64_t)k};
        if (late() || kinds(NULL, 0) || phone_game_write(g_work + 128, ask, (uint32_t)k * 4) != PHONE_GAME_OK || call("parts", g_cave, a, 6, r) || !r[0] ||
            rd(g_work + 128 + 1024, got, (uint32_t)k * sizeof *got)) return -1;
        for (int q = 0; q < k; q++) if (got[q].token != ask[q]) got[q] = (struct item){.token = ask[q]};
        remember(got, k);
    }
    return 0;
}
// Walk a table in the game, 4096 entries a call; `each` gets what it found, `size` bytes apiece. How many, -1: failed.
static int scan(int what, uint64_t table, uint64_t type, uint64_t key, int size, void (*each)(const uint8_t *, int)) {
    static _Alignas(8) uint8_t buf[WORK]; uint64_t at = 0, r[3]; int found = 0; double t0 = phone_now();
    do {
        uint64_t a[10] = {6, (uint64_t)what, table, D_BASE, type, at, 4096, g_work, WORK - 128, key};
        if (late() || call("scan", g_cave, a, 10, r)) return -1;
        if (!r[2] || r[0] <= at || r[1] * size > WORK - 128) { phone_log("table %#llx can't be read (%llu, %llu, %llu)", (unsigned long long)table, (unsigned long long)r[0], (unsigned long long)r[1], (unsigned long long)r[2]); return -1; }
        if (r[1]) { if (rd(g_work + 128, buf, (uint32_t)r[1] * size)) return -1; each(buf, (int)r[1]); found += (int)r[1]; }
        at = r[0];
    } while (at < r[2]);
    phone_log("table %#llx: %llu entries, %d found in %.2f s", (unsigned long long)table, (unsigned long long)r[2], found, phone_now() - t0);
    return found;
}

static enum spawn_code tune_setup(void) {
    static int pid, ok;
    g_late = phone_now() + JOB_S;
    enum spawn_code c = setup();
    if (c != SP_OK) return c;
    if (pid != g_pid) {
        static const struct code code[] = {
            {"FIT", N_FIT, 1}, {"TAKE_OFF", N_TAKE_OFF, 1}, {"REPAIR", N_REPAIR, 1}, {"WASH", N_WASH, 1},
            {"STYLE", N_STYLE, 1}, {"TEXT_READY", N_TEXT_READY, 1}, {"TEXT_LOAD", N_TEXT_LOAD, 1}, {"CAR_DATA", F_CAR_DATA, 0}, {"LABEL", F_LABEL, 0},
        };
        ok = code_is_there(code, sizeof code / sizeof *code); pid = g_pid;
    }
    if (!ok) return SP_WRONG_GAME;
    if (g_known_pid != g_pid) {
        g_nitems = g_npaints = g_colors_ready = 0; g_known_pid = g_pid;
        g_work = phone_data_alloc("ransom.work", WORK);
        phone_log("work space at %#llx (%d)", (unsigned long long)g_work, phone_code_status());
    }
    if (!g_work) { g_known_pid = 0; return SP_NO_PARTS; }
    return SP_OK;
}

// ---- a car ----
struct car { uint64_t ref[2], data, model; uint32_t preset; struct place at; };
static int is_ref(const uint64_t r[2]) { return r[0] || r[1]; }
static int g_look_st;           // why look failed: PHONE_NATIVE_*, 0: the car isn't there
static int look(const uint64_t ref[2], struct car *c) {        // 0: it's there
    uint64_t a[5] = {4, F_ENTITY_OF_REF, F_CAR_DATA, ref[0], ref[1]}, r[3], info; uint8_t e[0xa0];
    g_look_st = 0;
    if (!is_ref(ref) || (g_look_st = call("look", g_cave, a, 5, r)) || !r[0] || !r[1] || rd(r[0], e, sizeof e) || e[0x30] != 2) return -1;
    c->ref[0] = ref[0]; c->ref[1] = ref[1]; c->data = r[1];
    memcpy(&info, e + 0x20, 8); place_of(e, &c->at);
    return !info || rd(info + 0x60, &c->model, 8) || rd(c->data + 0x2e0, &c->preset, 4) ? -1 : 0;
}
// The car the player means: the one they're in, else the one they were in last or had delivered, if it's close by.
static enum spawn_code find_car(struct car *c) {
    uint64_t ped[3], r[3]; struct place me; int st;
    if ((st = call("PLAYER_PED_ID", g_player_id, NULL, 0, ped))) return call_error(st);
    if (!is_ref(ped) || player_place(&me)) return SP_NOT_READY;
    for (int last = 0; last < 2; last++) {
        uint64_t a[3] = {ped[0], ped[1], (uint64_t)last};
        if ((st = call("VEHICLE_PED_IS_IN", N_VEHICLE_PED_IS_IN, a, 3, r))) return call_error(st);
        if (is_ref(r) && !look(r, c) && (!last || hypotf(c->at.x - me.x, c->at.y - me.y) < 30)) return SP_OK;
    }
    if (is_ref(g_last) && !look(g_last, c) && hypotf(c->at.x - me.x, c->at.y - me.y) < 30) return SP_OK;
    return SP_NO_CAR;
}
static int fitted(const struct car *c, struct build *b) {      // what's on it: 0, or -1 when it can't be read
    uint8_t h[0x10]; uint32_t n; uint64_t list; static uint64_t at[1024];
    b->model = c->model; b->n = 0;
    if (rd(c->data + 0x304, &n, 4) || rd(c->data + 0x308, h, 8)) return -1;
    list = u64(h, 0);
    if (n > 1024 || (n && (!list || rd(list, at, n * 8)))) return -1;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t e[0x20];
        if (!at[i] || rd(at[i], e, sizeof e) || u64(e, 0) != V_PART) continue;
        if (b->n == TOKENS_MAX) { phone_log("more than %d parts on this car", TOKENS_MAX); break; }
        b->token[b->n++] = u32(e, 0x1c);
    }
    return need(b->token, b->n);
}
static int has(const struct build *b, uint32_t token) { for (int i = 0; i < b->n; i++) if (b->token[i] == token) return 1; return 0; }
static uint32_t in_cat(const struct build *b, uint32_t cat) {
    for (int i = 0; i < b->n; i++) { const struct item *it = item(b->token[i]); if (it && it->cat == cat) return it->token; }
    return 0;
}
int tune_is_fitted(uint32_t token) { return has(&T.fitted, token); }

// The paint we put on. If the game doesn't list paint among a car's parts, a saved car gets its colours from here.
static struct { uint64_t ref[2]; int pid, n; uint32_t token[10]; } g_painted;
static void painted(const uint64_t ref[2], uint32_t token) {
    const struct item *it = item(token); int k = 0;
    if (!it) return;
    if (g_painted.pid != g_pid || memcmp(g_painted.ref, ref, 16)) { memset(&g_painted, 0, sizeof g_painted); g_painted.pid = g_pid; memcpy(g_painted.ref, ref, 16); }
    for (; k < g_painted.n; k++) { const struct item *o = item(g_painted.token[k]); if (o && o->cat == it->cat) break; }
    if (k == 10) return;
    if (k == g_painted.n) g_painted.n++;
    g_painted.token[k] = token;
}

static void painted_too(const uint64_t ref[2], struct build *b) {     // paint of ours the game doesn't list
    if (g_painted.pid != g_pid || memcmp(g_painted.ref, ref, 16)) return;
    for (int i = 0; i < g_painted.n && b->n < TOKENS_MAX; i++) {
        const struct item *it = item(g_painted.token[i]);
        if (it && !in_cat(b, it->cat)) b->token[b->n++] = it->token;
    }
}
int car_read(const uint64_t ref[2], struct build *b) {
    struct car c;
    if (look(ref, &c) || fitted(&c, b)) return -1;
    painted_too(ref, b);
    return 0;
}
int paints_of(const struct build *b, uint32_t t[10]) { int n = 0; for (int i = 0; i < b->n && n < 10; i++) { const struct item *it = item(b->token[i]); if (it && is_paint(it->cat)) t[n++] = it->token; } return n; }
int fit_many(const struct fit *f, int n, int *there) {      // 9 a call: not too much for one frame of the game
    uint64_t r[3]; int st;
    *there = 0;
    for (int i = 0; i < n; i += 9) {
        int k = n - i < 9 ? n - i : 9; uint64_t a[5] = {8, F_ENTITY_OF_REF, N_FIT, g_work, (uint64_t)k};
        if (phone_game_write(g_work + 128, f + i, (uint32_t)k * sizeof *f) != PHONE_GAME_OK) return PHONE_NATIVE_NOGAME;
        if ((st = call("fits", g_cave, a, 5, r))) return st;
        *there += (int)r[0];
    }
    return 0;
}
static int fit(const uint64_t ref[2], uint32_t token) { uint64_t a[3] = {ref[0], ref[1], token}, r[3]; return call("FIT", N_FIT, a, 3, r); }
static int take_off(const uint64_t ref[2], uint32_t token) { uint64_t a[3] = {ref[0], ref[1], token}, r[3]; return call("TAKE_OFF", N_TAKE_OFF, a, 3, r); }

// ---- what fits ----
#define LIST_MAX 4096
static uint32_t g_list[LIST_MAX]; static int g_nlist;                            // tokens
static uint32_t g_fits[LIST_MAX]; static int g_nfits, g_fits_pid;                // all a car model takes,
static uint32_t g_styles[STYLES_MAX]; static int g_nstyles;                      // its complete looks,
static uint64_t g_fits_model; static uint32_t g_fits_preset, g_wheel_bolts; static int g_wheel_type;   // and which one
static void add(uint32_t *list, int *n, uint32_t token) {
    for (int k = 0; k < *n; k++) if (list[k] == token) return;
    if (token && *n < LIST_MAX) list[(*n)++] = token;
}
static void each_token(const uint8_t *b, int n) { for (int i = 0; i < n; i++) add(g_fits, &g_nfits, u32(b, 4 * i)); }
static void each_style(const uint8_t *b, int n) { for (int i = 0; i < n && g_nstyles < STYLES_MAX; i++) g_styles[g_nstyles++] = u32(b, 4 * i); }
static int fits(const struct car *c, uint32_t cat) {                             // -> g_list; -1: couldn't look
    if (g_fits_pid != g_pid || g_fits_model != c->model || g_fits_preset != c->preset) {
        g_fits_pid = 0; g_nfits = 0;
        if (c->preset) scan(3, D_PRESETS, V_PRESET, c->preset, 4, each_token);
        if (scan(2, D_KITS, V_KIT, c->model, 4, each_token) < 0 || need(g_fits, g_nfits)) return -1;
        g_nstyles = 0; scan(4, D_KITS, V_KIT, c->model, 4, each_style);
        g_fits_pid = g_pid; g_fits_model = c->model; g_fits_preset = c->preset;
    }
    g_nlist = 0;
    for (int i = 0; i < g_nfits; i++) { const struct item *it = item(g_fits[i]); if (it && (!cat || it->cat == cat)) g_list[g_nlist++] = it->token; }
    return 0;
}
static int wheel_type(uint64_t f) { return f & 0x20000000040ull ? 2 : f & 0x484 ? 0 : f & 0x28 ? 1 : f & 0x200 ? 3 : 4; }
static void each_wheel(const uint8_t *b, int n) {     // other cars' wheels: the same bolts, and the type asked for
    const struct item *it = (const struct item *)b; static struct item good[WORK / sizeof(struct item)]; int k = 0;
    for (int i = 0; i < n; i++) if (it[i].extra == g_wheel_bolts && (g_wheel_type < 0 || wheel_type(it[i].flags) == g_wheel_type)) { good[k++] = it[i]; add(g_list, &g_nlist, it[i].token); }
    remember(good, k);
}

// ---- names ----
static void tidy(char *s) {      // no ~codes~ or <tags>, no half a character at the end
    char *o = s; size_t n;
    for (char *p = s; *p; p++) {
        char end = *p == '~' ? '~' : *p == '<' ? '>' : 0, *q = end ? strchr(p + 1, end) : NULL;
        if (q) { p = q; continue; }
        if (!end) *o++ = *p;
    }
    *o = 0; n = strlen(s);
    size_t k = n; while (k && ((uint8_t)s[k - 1] & 0xc0) == 0x80) k--;
    if (k && (uint8_t)s[k - 1] >= 0xc0) { int want = (uint8_t)s[k - 1] >= 0xf0 ? 3 : (uint8_t)s[k - 1] >= 0xe0 ? 2 : 1; if ((int)(n - k) < want) s[k - 1] = 0; }
}
static void name_parts(const char *kind) {      // T.parts' names in the game's language, else "Spoiler 3"
    uint64_t a[2] = {TEXT_FILE, 0}, r[3]; int ready = 0;
    for (int k = 0; k < 20 && !ready && !late(); k++) {
        if (call("TEXT_READY", N_TEXT_READY, a, 2, r)) break;
        if ((ready = r[0] & 1)) break;
        if (!k && call("TEXT_LOAD", N_TEXT_LOAD, a, 2, r)) break;
        usleep(100000);
    }
    for (int i = 0; i < T.nparts; i += 32) {
        struct { uint32_t label[32]; char text[32][48]; } b; int n = T.nparts - i < 32 ? T.nparts - i : 32, any = 0;
        memset(&b, 0, sizeof b);
        for (int k = 0; k < n; k++) { const struct item *it = item(T.parts[i + k].token); if (it && (b.label[k] = it->label)) any = 1; }
        uint64_t c[5] = {5, F_LABEL, D_LABELS, g_work, (uint64_t)n};
        int ok = ready && any && !late() && phone_game_write(g_work + 128, &b, sizeof b) == PHONE_GAME_OK && !call("texts", g_cave, c, 5, r) && !rd(g_work + 128, &b, sizeof b);
        for (int k = 0; k < n; k++) {
            char *to = T.parts[i + k].name;
            to[0] = 0;
            if (ok) { b.text[k][47] = 0; tidy(b.text[k]); snprintf(to, 48, "%s", b.text[k]); }
            if (!to[0]) snprintf(to, 48, "%.36s %d", kind, i + k + 1);
        }
    }
}

// ---- the jobs ----
static enum spawn_code list_cats(const struct car *c) {
    static uint16_t count[NPART_CATS];
    memset(count, 0, sizeof count); T.ncats = 0;
    if (fits(c, 0)) return SP_NO_PARTS;
    memcpy(T.styles, g_styles, sizeof T.styles); T.nstyles = g_nstyles;
    for (int i = 0; i < g_nlist; i++) for (int k = 0; k < NPART_CATS; k++) if (PART_CATS[k].hash == item(g_list[i])->cat) count[k]++;
    for (int k = 0; k < NPART_CATS; k++) {      // worth a row: two or more to pick from, one that isn't on yet, or other cars' wheels
        int on = in_cat(&T.fitted, PART_CATS[k].hash) != 0;
        if (count[k] >= 2 || (on ? PART_CATS[k].wide : count[k] == 1)) T.cats[T.ncats++] = (uint8_t)k;
    }
    return SP_DONE;
}
static enum spawn_code list_parts(const struct car *c, int cat, int wheels) {
    const struct part_cat *pc = &PART_CATS[cat]; uint32_t on = in_cat(&T.fitted, pc->hash);
    T.nparts = 0;
    if (fits(c, pc->hash)) return SP_NO_PARTS;
    if (pc->wide && on) {
        g_wheel_bolts = item(on)->extra; g_wheel_type = wheels;
        if (kinds(&pc->hash, 1) || scan(0, D_PARTS, V_PART, 1, sizeof(struct item), each_wheel) < 0) return SP_NO_PARTS;
    }
    for (int i = 0; i < g_nlist && T.nparts < PARTS_MAX; i++)
        if (wheels < 0 || wheel_type(item(g_list[i])->flags) == wheels) T.parts[T.nparts++].token = g_list[i];
    name_parts(pc->name);
    return SP_DONE;
}
static void each_part(const uint8_t *b, int n) { remember((const struct item *)b, n); }
static void each_colour(const uint8_t *b, int n) {
    for (int i = 0; i < n && g_npaints < COLORS_MAX; i++) {
        uint32_t c[4]; memcpy(c, b + 16 * i, 16);
        struct paint *p = &g_paints[g_npaints++];
        *p = (struct paint){c[0], c[1], 14, c[3] == 0x5d2e645e ? 0 : c[3] == 0x99f27950 ? 2 : c[3] == 0x42a53815 ? 3 : 1};
        for (int k = 0; k < 14; k++) if (c[2] == FAMILIES[k]) p->family = (uint8_t)k;
    }
}
static int know_colors(void) {      // every paint there is, once per run of the game
    uint32_t want[10];
    if (g_colors_ready) return 0;
    memcpy(want, ZONE_PAINT, 20); memcpy(want + 5, ZONE_COAT, 20); g_npaints = 0;
    if (scan(1, D_PAINTS, V_PAINT, 0, 16, each_colour) < 0 || kinds(want, 10) || scan(0, D_PARTS, V_PART, 10, sizeof(struct item), each_part) < 0) return -1;
    qsort(g_paints, g_npaints, sizeof *g_paints, by_u32);
    g_colors_ready = 1;
    return 0;
}
static int by_look(const void *a, const void *b) {   // dark to light within a family
    const struct color *x = a, *y = b;
    #define LUM(c) (((c)->rgb >> 16) * 2 + ((c)->rgb >> 8 & 255) * 5 + ((c)->rgb & 255))
    int d = (int)x->family - y->family; if (!d) d = (int)LUM(x) - (int)LUM(y);
    return d ? d : x->token < y->token ? -1 : x->token > y->token;
}
static enum spawn_code list_colors(int zone) {
    T.ncolors = 0;
    if (know_colors()) return SP_NO_PARTS;
    uint32_t cat = ZONE_PAINT[zone ? zone - 1 : 0];
    for (int i = 0; i < g_nitems && T.ncolors < COLORS_MAX; i++) {
        const struct paint *p = g_items[i].cat == cat && g_items[i].extra ? paint(g_items[i].extra) : NULL;
        if (p) T.colors[T.ncolors++] = (struct color){g_items[i].token, p->id, p->rgb, p->family, p->shade};
    }
    qsort(T.colors, T.ncolors, sizeof *T.colors, by_look);
    return SP_DONE;
}
static uint32_t paint_token(uint32_t cat, uint32_t id) { for (int i = 0; i < g_nitems; i++) if (g_items[i].cat == cat && g_items[i].extra == id) return g_items[i].token; return 0; }
static enum spawn_code put_paint(const struct car *c, int zone, uint32_t id) {
    int first = zone ? zone - 1 : 0, last = zone ? zone - 1 : 2, done = 0;
    if (know_colors()) return SP_NO_PARTS;
    for (int z = first; z <= last; z++) {
        uint32_t t[2] = {paint_token(ZONE_PAINT[z], id), paint_token(ZONE_COAT[z], id)};
        for (int k = 0; k < 2; k++) if (t[k]) { int st = fit(c->ref, t[k]); if (st) return call_error(st); painted(c->ref, t[k]); done++; }
    }
    return done ? SP_DONE : SP_REFUSED;
}
static enum spawn_code put_part(const struct car *c, int cat, uint32_t token) {
    struct build b; uint32_t old; int st;
    if (fitted(c, &b)) return SP_CAR_GONE;
    if (has(&b, token)) return SP_DONE;
    old = in_cat(&b, PART_CATS[cat].hash);
    if (old && (st = take_off(c->ref, old))) return call_error(st);
    if (!(st = fit(c->ref, token)))
        for (int k = 0; k < 20 && !late(); k++) { usleep(100000); if (!fitted(c, &b) && has(&b, token)) return SP_DONE; }
    phone_log("part %08x didn't go on, putting %08x back", token, old);
    if (old) fit(c->ref, old);
    return st ? call_error(st) : SP_REFUSED;
}
// Make a car like b: off with what b doesn't have, on with what it does. Paint is only ever put on, over the old.
int tune_apply(const uint64_t ref[2], const struct build *b) {
    struct car c; struct build now; int missing = b->n;
    if (tune_setup() != SP_OK || look(ref, &c) || c.model != b->model || need(b->token, b->n)) { phone_log("can't tune this one"); return missing; }
    g_late = phone_now() + APPLY_S;
    int known = 0;
    for (int i = 0; i < b->n; i++) known += item(b->token[i]) != NULL;
    if (known * 5 < b->n * 4) { phone_log("the game only knows %d of these %d parts: left as it is", known, b->n); return missing; }     // (never strip a car for a list that isn't its own)
    for (int pass = 0; pass < 2; pass++) {
        if (fitted(&c, &now)) return missing;
        for (int i = 0; i < now.n && !late(); i++) {
            const struct item *it = item(now.token[i]);
            if (it && !has(b, it->token) && !is_paint(it->cat)) take_off(ref, it->token);
        }
        for (int i = 0; i < b->n && !late(); i++) {
            const struct item *it = item(b->token[i]);
            if (!it || (has(&now, it->token) && !is_paint(it->cat))) continue;
            if (is_paint(it->cat) ? pass == 0 : 1) { fit(ref, it->token); if (is_paint(it->cat)) painted(ref, it->token); }
        }
        usleep(500000);
        if (fitted(&c, &now)) return missing;
        missing = 0;
        for (int i = 0; i < b->n; i++) { const struct item *it = item(b->token[i]); if (!has(&now, b->token[i]) && !(it && is_paint(it->cat))) missing++; }
        if (!missing) break;
    }
    phone_log("tuning: %d parts, %d missing", b->n, missing);
    return missing;
}

// The player's own from now on, as far as the game goes: no tracker, alarm, locks or stolen mark, not for others to steal,
// and a garage takes it. (The natives and their order: mod-vehicle-tracker-remover.)
static enum spawn_code make_own(const struct car *c) {
    static const struct { struct code n; uint64_t arg; int must; } own[] = {
        {{"can be stolen", 0x6f521d0, 1}, 0, 0}, {{"stolen", 0x719ae40, 1}, 0, 1}, {{"brings police", 0x71beb60, 1}, 0, 0},
        {{"alarm", 0x7195290, 1}, 0, 0}, {{"undriveable", 0x71a3fa0, 1}, 0, 0}, {{"hotwire", 0x71c2f80, 1}, 0, 0}, {{"immobiliser", 0x71b7530, 1}, 0, 0},
        {{"locked for players", 0x71c1dc0, 1}, 0, 0}, {{"no entry if locked", 0x71c8820, 1}, 0, 0}, {{"door locks", 0x71a3c20, 1}, 1, 0},
        {{"owned by player", 0x71bd0e0, 1}, 1, 1}, {{"player's car", 0x71bd200, 1}, 1, 1}, {{"garage may save it", 0x71c71d0, 1}, 1, 1},
        {{"not for thieves", 0x71bebc0, 1}, 1, 0},
    };
    const int n = sizeof own / sizeof *own; uint64_t r[3];
    for (int i = 0; i < n; i++) if (!code_is_there(&own[i].n, 1)) return SP_WRONG_GAME;       // all of them, before the first
    for (int i = 0; i < n; i++) {
        uint64_t a[3] = {c->ref[0], c->ref[1], own[i].arg}; int st = call(own[i].n.name, own[i].n.at, a, 3, r);
        if (st && own[i].must) return call_error(st);
        if (late()) return SP_SLOW;
    }
    return SP_DONE;
}
// ---- the Mad Lab ----
#define NHUES HUES
static struct { uint32_t id, rgb; } g_hues[NHUES]; static int g_hues_pid;      // round the colour wheel: 0 red, 8 green, 16 blue
static struct { uint64_t ref[2]; int pid; struct build b; } g_before;           // the car as it first came in
static int rnd(int n) { static int seeded; if (!seeded) { srand((unsigned)(phone_now() * 1000)); seeded = 1; } return rand() % n; }
static int know_hues(void) {        // the game's brightest paint for each
    if (know_colors()) return -1;
    if (g_hues_pid == g_pid) return 0;
    for (int h = 0; h < NHUES; h++) {
        int at = h * 6 / NHUES, up = (h * 6 * 255 / NHUES) % 255, best = 1 << 30;
        const int up_ = up, down = 255 - up, wheel[6][3] = {{255, up_, 0}, {down, 255, 0}, {0, 255, up_}, {0, down, 255}, {up_, 0, 255}, {255, 0, down}};
        for (int i = 0; i < g_nitems; i++) {
            const struct paint *p = g_items[i].cat == ZONE_PAINT[0] && g_items[i].extra ? paint(g_items[i].extra) : NULL;
            if (!p) continue;
            int d[3] = {(int)(p->rgb >> 16 & 255) - wheel[at][0], (int)(p->rgb >> 8 & 255) - wheel[at][1], (int)(p->rgb & 255) - wheel[at][2]};
            int far = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
            if (far < best) { best = far; g_hues[h].id = p->id; g_hues[h].rgb = p->rgb; }
        }
        if (best == 1 << 30) return -1;
    }
    g_hues_pid = g_pid;
    return 0;
}
int hue_tokens(int hue, uint32_t t[3]) {
    static uint32_t all[NHUES][3]; static int pid;
    if (know_hues()) return -1;
    if (pid != g_pid) { for (int h = 0; h < NHUES; h++) for (int z = 0; z < 3; z++) all[h][z] = paint_token(ZONE_PAINT[z], g_hues[h].id); pid = g_pid; }
    if (t) memcpy(t, all[hue], 12);
    return 0;
}
enum spawn_code car_here(uint64_t ref[2], uint64_t *model) {
    struct car c; enum spawn_code k = tune_setup();
    if (k != SP_OK || (k = find_car(&c)) != SP_OK) return k;
    ref[0] = c.ref[0]; ref[1] = c.ref[1]; *model = c.model;
    return SP_OK;
}
int car_where(const uint64_t ref[2], struct place *p) { struct car c; if (tune_setup() != SP_OK || look(ref, &c)) return -1; *p = c.at; return 0; }
static enum spawn_code last_car(struct car *c, struct place *me, int *in) {
    uint64_t ped[3], r[3]; int st;
    if ((st = call("PLAYER_PED_ID", g_player_id, NULL, 0, ped))) return call_error(st);
    if (!is_ref(ped) || player_place(me)) return SP_NOT_READY;
    for (int last = 0; last < 2; last++) {
        uint64_t a[3] = {ped[0], ped[1], (uint64_t)last};
        if ((st = call("VEHICLE_PED_IS_IN", N_VEHICLE_PED_IS_IN, a, 3, r))) return call_error(st);
        *in = !last;
        if (is_ref(r) && !look(r, c)) return SP_OK;
    }
    return is_ref(g_last) && !look(g_last, c) ? SP_OK : SP_NONE;
}
enum spawn_code car_far(uint64_t ref[2], struct build *b) {
    struct car c; struct place me; int in; enum spawn_code k = tune_setup();
    if (k != SP_OK || (k = last_car(&c, &me, &in)) != SP_OK) return k;
    if (in) return SP_IN_USE;
    if (car_read(c.ref, b)) return SP_NO_PARTS;
    ref[0] = c.ref[0]; ref[1] = c.ref[1];
    return SP_OK;
}
static enum spawn_code clown(const struct car *c) {        // every part its own colour, far from the one before
    int hue = rnd(NHUES), done = 0;
    if (know_hues()) return SP_NO_PARTS;
    for (int z = 0; z < 5 && !late(); z++, hue = (hue + 7 + rnd(5)) % NHUES) { enum spawn_code k = put_paint(c, z + 1, g_hues[hue].id); if (k == SP_DONE) done++; else if (k != SP_REFUSED) return k; }
    return done ? SP_DONE : SP_REFUSED;
}
static enum spawn_code crazy_wheels(const struct car *c) { // each axle whatever rims have its bolts
    static const uint8_t rims[] = {0, 2, 8}; int done = 0;
    for (int k = 0; k < 3 && !late(); k++) {
        uint32_t hash = PART_CATS[rims[k]].hash, on = in_cat(&T.fitted, hash);
        if (!on || !item(on)->extra) continue;
        g_nlist = 0; g_wheel_bolts = item(on)->extra; g_wheel_type = rnd(5);
        for (int again = 0; again < 2 && g_nlist < 2; again++, g_wheel_type = -1) if (kinds(&hash, 1) || scan(0, D_PARTS, V_PART, 1, sizeof(struct item), each_wheel) < 0) return SP_NO_PARTS;
        for (int tries = 0; tries < 4 && g_nlist; tries++) {
            uint32_t t = g_list[rnd(g_nlist)];
            if (t == on) continue;
            enum spawn_code r = put_part(c, rims[k], t);
            if (r == SP_DONE) { done++; break; }
            if (r != SP_REFUSED) return r;
        }
    }
    return done ? SP_DONE : SP_REFUSED;
}
static int holds_it_up(uint32_t cat) { return cat == 0xd418625e || cat == 0x7570e9f7 || cat == 0x0ab3d718; }     // chassis, body shell, heli body
static enum spawn_code any_parts(const struct car *c) {    // one of everything that's on the shelf for this car
    static struct { uint32_t was, is; } swap[NPART_CATS]; int n = 0, done = 0; struct build now;
    if (fits(c, 0)) return SP_NO_PARTS;
    for (int k = 0; k < NPART_CATS && !late(); k++) {
        const struct part_cat *pc = &PART_CATS[k]; uint32_t pick = 0; int seen_n = 0;
        if (pc->group < GR_BODY || pc->group > GR_LOOKS || holds_it_up(pc->hash)) continue;
        uint32_t on = in_cat(&T.fitted, pc->hash);
        for (int i = 0; i < g_nlist; i++) if (g_list[i] != on && item(g_list[i])->cat == pc->hash && !rnd(++seen_n)) pick = g_list[i];
        if (!pick) continue;
        int st = on ? take_off(c->ref, on) : 0;
        if (!st) st = fit(c->ref, pick);
        if (st) { if (on) fit(c->ref, on); return call_error(st); }
        swap[n].was = on; swap[n++].is = pick;
    }
    if (!n) return SP_REFUSED;
    usleep(700000);
    if (fitted(c, &now)) return SP_CAR_GONE;
    for (int i = 0; i < n; i++) if (has(&now, swap[i].is)) done++; else if (swap[i].was) fit(c->ref, swap[i].was);
    phone_log("%d of %d random parts went on", done, n);
    return done ? SP_DONE : SP_REFUSED;
}
static enum spawn_code strip(const struct car *c) {        // off with what hangs on the outside. The doors stay: they're needed to get in
    static const uint32_t off[] = {0xe7a4b1f5, 0xff4fb4a6, 0x8d48fd33, 0x659da09b, 0x8cb81681, 0x473ddc0c, 0xe646752c, 0x5a4394ab, 0xb32aea33, 0xa44b452a, 0x15c4ca9b, 0x32418394, 0x7057084c,
        0xf7df3bd4, 0x47f5fa25, 0xb55e9119, 0x170c3d78, 0xf8b27977, 0x707a6c65, 0xa0e3ab7f, 0x487b1907, 0x06def7cd, 0x18729f39, 0x5405652c, 0x6e5e9918, 0xef9f3dc2, 0x7029e21b, 0x54376a3c, 0xc62a212a, 0x8d0cf489, 0xbe7ef588};
    int done = 0;
    for (int i = 0; i < T.fitted.n && !late(); i++) {
        const struct item *it = item(T.fitted.token[i]);
        for (unsigned k = 0; it && k < sizeof off / sizeof *off; k++) if (off[k] == it->cat) { int st = take_off(c->ref, it->token); if (st) return call_error(st); done++; break; }
    }
    return done ? SP_DONE : SP_REFUSED;
}
static enum spawn_code lab(const struct car *c, struct tune_job *j) {
    switch (j->lab) {
    case LAB_CLOWN: return clown(c);
    case LAB_WHEELS: return crazy_wheels(c);
    case LAB_PARTS: return any_parts(c);
    case LAB_STRIP: return strip(c);
    case LAB_SHIELD: {
        static const struct code n = {"INVINCIBLE", N_INVINCIBLE, 1}; uint64_t a[3] = {c->ref[0], c->ref[1], j->on != 0}, r[3]; int st;
        if (!code_is_there(&n, 1)) return SP_WRONG_GAME;
        return (st = call(n.name, n.at, a, 3, r)) ? call_error(st) : SP_DONE;
    }
    case LAB_UNDO:
        j->on = 0;
        if (g_before.pid != g_pid || memcmp(g_before.ref, c->ref, 16)) return SP_NO_PARTS;
        for (int i = 0; i < g_before.b.n; i++) { const struct item *it = item(g_before.b.token[i]); j->on |= it && is_paint(it->cat); }
        tune_apply(c->ref, &g_before.b);
        return late() ? SP_SLOW : SP_DONE;
    case NLABS: break;
    }
    return SP_REFUSED;
}
void *glow_run(void *arg) {
    static struct { uint64_t ref[2]; int pid, hue; struct place at; double t; } g;
    struct glow_job *j = arg; struct car c; double t0 = phone_now(); int hue = 0;
    g_any_time = 1;
    if ((j->code = tune_setup()) != SP_OK) goto out;
    if (j->first) {
        if ((j->code = find_car(&c)) != SP_OK) goto out;
        g.ref[0] = c.ref[0]; g.ref[1] = c.ref[1]; g.pid = g_pid; g.hue = -1; g.at = c.at; g.t = t0;
    } else if (g.pid != g_pid) { j->code = SP_CAR_GONE; goto out; }
    else if (look(g.ref, &c)) { j->code = g_look_st ? call_error(g_look_st) : SP_CAR_GONE; goto out; }
    if (know_hues()) { j->code = SP_NO_PARTS; goto out; }
    switch (j->mode) {
    case GLOW_POLICE: hue = j->step & 1 ? 16 : 0; break;
    case GLOW_DISCO: hue = (g.hue + 4 + rnd(NHUES - 7)) % NHUES; break;
    case GLOW_SPEED: {                           // standing still: blue; over 180 km/h: red
        double dt = phone_now() - g.t, v = dt > 0.05 ? hypotf(c.at.x - g.at.x, c.at.y - g.at.y) / dt : 0;
        hue = v >= 50 ? 0 : 16 - (int)(v * 16 / 50);
        g.at = c.at; g.t = phone_now();
        break;
    }
    default: hue = j->step % NHUES;
    }
    j->code = SP_DONE;
    if (hue != g.hue) {
        uint32_t t[3]; struct fit f[3]; int n = 0, there; hue_tokens(hue, t);
        for (int k = 0; k < 3; k++) if (t[k]) { f[n].ref[0] = c.ref[0]; f[n].ref[1] = c.ref[1]; f[n++].token = t[k]; painted(c.ref, t[k]); }
        int st = fit_many(f, n, &there);
        if (st) j->code = call_error(st); else g.hue = hue;
    }
    if (j->first) phone_log("living paint %d: a step takes %.2f s", j->mode, phone_now() - t0);
out:
    g_any_time = 0;
    return NULL;
}
static enum spawn_code simple(const struct car *c, const char *what, uint64_t fn) {
    uint64_t r[3]; int st = call(what, fn, c->ref, 2, r);
    return st ? call_error(st) : SP_DONE;
}
void *tune_run(void *arg) {
    struct tune_job *j = arg; struct car c; double t0 = phone_now();
    phone_log("workshop job %d", j->op);
    if ((j->code = tune_setup()) != SP_OK) return NULL;
    if (j->op == TUNE_QUICK || j->op == TUNE_KEEP || j->op == TUNE_WHERE) {      // without the workshop
        struct place me; int in = 0;
        g_any_time = j->op == TUNE_KEEP;
        if (j->op == TUNE_QUICK) {
            if ((j->code = find_car(&c)) == SP_OK && (j->code = simple(&c, "REPAIR", N_REPAIR)) == SP_DONE) j->code = simple(&c, "WASH", N_WASH);
        } else if ((j->code = last_car(&c, &me, &in)) == SP_OK) {
            float x = c.at.x - me.x, y = c.at.y - me.y;
            j->metres = in ? 0 : (int)(hypotf(x, y) + 0.5f); j->way = (int)lroundf(atan2f(x, y) / 0.78539816f) & 7; j->code = SP_DONE;
            if (j->op == TUNE_KEEP && in) j->code = simple(&c, "REPAIR", N_REPAIR);
        }
        g_any_time = 0;
        return NULL;
    }
    if (j->op == TUNE_OPEN) {
        if ((j->code = find_car(&c)) != SP_OK) return NULL;
        T.car[0] = c.ref[0]; T.car[1] = c.ref[1]; T.model = c.model;
    } else if (look(T.car, &c) || c.model != T.model) { j->code = SP_CAR_GONE; return NULL; }
    if (fitted(&c, &T.fitted)) { j->code = SP_NO_PARTS; return NULL; }
    j->code = SP_DONE;
    switch (j->op) {
    case TUNE_OPEN:
        if (g_before.pid != g_pid || memcmp(g_before.ref, c.ref, 16)) { g_before.pid = g_pid; memcpy(g_before.ref, c.ref, 16); g_before.b = T.fitted; }
        j->code = list_cats(&c); phone_log("car %016llx: %d parts on it, %d kinds to choose", (unsigned long long)c.model, T.fitted.n, T.ncats); break;
    case TUNE_PARTS: j->code = list_parts(&c, j->cat, j->wheels); break;
    case TUNE_COLORS: j->code = list_colors(j->zone); break;
    case TUNE_FIT: j->code = put_part(&c, j->cat, j->token); fitted(&c, &T.fitted); break;
    case TUNE_PAINT: j->code = put_paint(&c, j->zone, j->paint); break;
    case TUNE_REPAIR: j->code = simple(&c, "REPAIR", N_REPAIR); break;
    case TUNE_WASH: j->code = simple(&c, "WASH", N_WASH); break;
    case TUNE_OWN: j->code = make_own(&c); break;
    case TUNE_QUICK: case TUNE_KEEP: case TUNE_WHERE: break;      // (done above)
    case TUNE_LAB: j->code = lab(&c, j); fitted(&c, &T.fitted); break;
    case TUNE_STYLE: {
        uint64_t a[3] = {c.ref[0], c.ref[1], j->token}, r[3]; int st = call("STYLE", N_STYLE, a, 3, r);
        if (st) { j->code = call_error(st); break; }
        usleep(700000);
        if (!look(T.car, &c) && !fitted(&c, &T.fitted)) list_cats(&c);
        j->code = SP_DONE;
        break;
    }
    case TUNE_READ: {
        painted_too(c.ref, &T.fitted);
        phone_log("saved: %d parts", T.fitted.n);
        break;
    }
    }
    if (stopped()) j->code = SP_CANCELLED;
    else if (phone_now() > g_late) j->code = SP_SLOW;
    phone_log("workshop job %d: result %d in %.1f s", j->op, j->code, phone_now() - t0);
    return NULL;
}
