#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "phone.h"
#include "proto.h"
#include "money.h"
#include "cave/cave.h"

// GTA VI 01.002.001. The money code has to be exactly this before we call it (addresses: GTA VI Web Menu).
#define F_COMPONENT 0x1edff60ull
#define F_AMOUNT    0x1eddb30ull
#define N_WAYPOINT  0x71165a0ull     // (x, y, z, 0), each a slot of its own (VISE's notes)
#define N_SET_MONEY 0x7036a10ull     // (ped, amount): what they have on them
#define N_SET_LOOT  0x6fc9bc0ull     // (thing, amount): what searching it gives
#define N_GET_MONEY 0x7035a50ull
#define N_WANTED    0x6fb9f60ull     // (ped, stars)
#define CASH        0x7c407083u
static const uint8_t COMPONENT[24] = {0x89,0xf8,0x25,0,0,0x3e,0,0x3d,0,0,6,0,0x75,0x3a,0x81,0xe7,0xff,0xff,1,0,0x0f,0xaf,0x3d,0xd1};
static const uint8_t AMOUNT[24] = {0x55,0x48,0x89,0xe5,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0x48,0x81,0xec,0x48,1,0,0,0x4c,0x8b,0x2d,0x5d};
static const uint32_t POTS[NPOTS] = {0x96f2de61, 0x545aa73a, 0x3cc9bcdc, 0xa1768710};
static uint64_t g_cave; static int g_pid;

static int rd(uint64_t at, void *b, uint32_t n) { return phone_game_read(at, b, n) != PHONE_GAME_OK; }
static uint64_t u64(const uint8_t *p) { uint64_t v; memcpy(&v, p, 8); return v; }
static enum game_code ready(void) {
    if (!phone_game_pid()) return G_NOT_READY;
    if (phone_game_supported() == 0) return G_WRONG_GAME;
    return phone_game_supported() == 1 && phone_syms_ready() ? G_OK : G_NOT_READY;
}
static enum game_code native_code(int st) {
    return !st ? G_OK : st == PHONE_NATIVE_OLDHOST ? G_HOST : st == PHONE_NATIVE_WRONG_GAME ? G_WRONG_GAME : st == PHONE_NATIVE_NOGAME ? G_NOT_READY : G_AWAY;
}
static enum game_code setup(void) {
    uint8_t a[24], b[24]; int pid = phone_game_pid(); enum game_code c = ready();
    if (c != G_OK) return c;
    if (g_cave && pid == g_pid) return G_OK;
    g_cave = 0;
    if (rd(F_COMPONENT, a, 24) || rd(F_AMOUNT, b, 24)) return G_NOT_READY;
    if (memcmp(a, COMPONENT, 24) || memcmp(b, AMOUNT, 24)) { phone_log("the money code isn't what we know: not calling it"); return G_WRONG_GAME; }
    uint32_t h = 2166136261u; char tag[32];
    for (unsigned i = 0; i < sizeof CAVE; i++) h = (h ^ CAVE[i]) * 16777619u;
    snprintf(tag, sizeof tag, "ransom.%08x", h);
    uint64_t at = phone_code_alloc(tag, sizeof CAVE, 0);
    int st = at ? phone_code_write(tag, 0, CAVE, sizeof CAVE, NULL) : phone_code_status();
    if (!at || st != PH_CODE_OK) { phone_log("no code space (%d)", st); return st == PH_CODE_NOGAME ? G_NOT_READY : G_HOST; }
    g_cave = at; g_pid = pid;
    return G_OK;
}
enum game_code cave_at(uint64_t *at) { enum game_code c = setup(); *at = g_cave; return c; }
static enum game_code player(uint8_t e[0xa0]) {      // the start of the player's entity
    uint64_t slot = phone_sym("PLAYER_PED_PTR"), ent;
    if (!slot) return G_WRONG_GAME;
    return rd(slot, &ent, 8) || !ent || rd(ent, e, 0xa0) || e[0x30] != 3 ? G_NOT_READY : G_OK;
}
static enum game_code pots(int64_t pot[NPOTS], uint64_t *inventory) {
    uint8_t e[0xa0]; uint32_t handle; enum game_code c = player(e);
    if (c != G_OK) return c;
    memcpy(&handle, e + 0x9c, 4);
    for (int i = 0; i < NPOTS; i++) {
        uint64_t a[4] = {handle, F_COMPONENT, F_AMOUNT, POTS[i]}, r[3] = {0};
        if ((c = native_code(phone_native(g_cave, a, 4, r, PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME))) != G_OK) return c;
        if (!r[0]) return G_NOT_READY;
        pot[i] = (int64_t)r[1]; *inventory = r[2];
    }
    return G_OK;
}

// ---- the wallet ----
// Money is an item in the player's inventory: +0x18 how much (i64), +0x38 -> +8 what it is (CASH). We follow the
// inventory's own pointers to every cash item that holds what the wallet holds. It has to be the only one.
#define NODES 24000
static int pointer(uint64_t v) { return v >= 0x10000000 && v < 0x800000000000ull && !(v & 7); }
static uint64_t g_node[NODES]; static uint32_t g_hash[1 << 16];
static int visit(uint64_t at, int *n) {
    uint32_t h = (uint32_t)((at >> 3) * 2654435761u >> 16);
    for (; g_hash[h & 0xffff]; h++) if (g_node[g_hash[h & 0xffff] - 1] == at) return 0;
    if (*n == NODES) return 0;
    g_node[*n] = at; g_hash[h & 0xffff] = (uint32_t)++*n;
    return 1;
}
static int is_cash(uint64_t item, int64_t holds) {
    uint8_t b[0x40]; uint32_t what; uint64_t kind;
    return !rd(item, b, sizeof b) && (int64_t)u64(b + 0x18) == holds && pointer(kind = u64(b + 0x38)) && !rd(kind + 8, &what, 4) && what == CASH;
}
#define FITS_MAX 6
static uint64_t g_fit[FITS_MAX]; static int g_nfits, g_looked;
static void find_wallets(uint64_t inventory, int64_t holds) {          // -> g_fit
    static uint8_t b[0x1000]; int n = 0; double end = phone_now() + 25;
    g_nfits = 0; memset(g_hash, 0, sizeof g_hash); visit(inventory, &n);
    for (int i = 0; i < n && phone_now() < end && !phone_job_cancelled(); i++) {
        uint32_t len = 0x1000 - (uint32_t)(g_node[i] & 0xfff);         // to the end of its page, then the next one
        for (int part = 0; part < 2; part++) {
            uint64_t from = part ? (g_node[i] | 0xfff) + 1 : g_node[i];
            if (rd(from, b, part ? 0x1000 : len)) break;
            for (uint32_t k = 0; k + 8 <= (part ? 0x1000 : len); k += 8) {
                uint64_t v = u64(b + k), at = from + k - 0x18; int have = 0;
                if ((int64_t)v == holds && g_nfits < FITS_MAX) {
                    for (int q = 0; q < g_nfits; q++) have |= g_fit[q] == at;
                    if (!have && is_cash(at, holds)) g_fit[g_nfits++] = at;
                }
                if (pointer(v) && i < 3000) visit(v, &n);
            }
        }
    }
    g_looked = n;
    phone_log("wallet: %d places looked at, %d fit", n, g_nfits);
}
// What the screen shows is a script's own copy: {its class, i32 wallet, i32 bank}, the class with MONEY_CLASS at +0x18. It
// lives in the scripts' 16 MB of memory; natives that take a pointer subtract that memory's start, so one of those says
// where it is. Only an object of that class that holds exactly the old amounts is written. (Found by VISE, MIT.)
#define MONEY_CLASS 0x8debfb98u
#define N_TAKES_POINTER 0x7113d60ull
static int show_wallet(int64_t was, int64_t bank, int64_t now) {
    static uint64_t field; static int pid; uint8_t code[0x200], c[0x1000]; uint64_t base = 0; int32_t old[2] = {(int32_t)was, (int32_t)bank}, have[2]; uint32_t kind; int fits = 0;
    if (pid != g_pid) { field = 0; pid = g_pid; }
    if (field && (rd(field, have, 8) || memcmp(have, old, 8))) field = 0;
    if (!field) {
        if (rd(N_TAKES_POINTER, code, sizeof code)) return 0;
        for (int i = 0; i + 7 <= (int)sizeof code && !base; i++) if ((code[i] == 0x48 || code[i] == 0x4c) && code[i + 1] == 0x2b && (code[i + 2] & 0xc7) == 0x05) {
            int32_t off; memcpy(&off, code + i + 3, 4);
            if (rd(N_TAKES_POINTER + (uint64_t)i + 7 + (uint64_t)(int64_t)off, &base, 8) || !pointer(base)) base = 0;
        }
        if (!base) { phone_log("the screen's amount: don't know where scripts keep things"); return 0; }
        double end = phone_now() + 20;
        for (uint64_t at = base; at < base + 0x1000000 && phone_now() < end && !phone_job_cancelled(); at += sizeof c) {
            if (rd(at, c, sizeof c)) continue;
            for (uint32_t k = 8; k + 8 <= sizeof c; k += 8) if (!memcmp(c + k, old, 8)) {
                uint64_t klass = u64(c + k - 8);
                if (klass >= 0x10000 && klass < 0x800000000000ull && !rd(klass + 0x18, &kind, 4) && kind == MONEY_CLASS) { field = at + k; fits++; }
            }
        }
        phone_log("the screen's amount: %d found", fits);
        if (fits != 1 || phone_job_cancelled()) { field = 0; return 0; }
    }
    int32_t to = (int32_t)now;
    return !rd(field, have, 8) && !memcmp(have, old, 8) && phone_game_write(field, &to, 4) == PHONE_GAME_OK;
}
void *screen_run(void *arg) { struct screen_job *j = arg; j->found = setup() == G_OK && show_wallet(j->was, j->bank, j->now); return NULL; }
// Write it, and read all the money again. 1: it's the wallet, 0: it isn't (and is as it was), -1: it couldn't be checked
static int try_wallet(uint64_t item, int64_t want, const int64_t before[NPOTS]) {
    int64_t after[NPOTS], now; uint64_t inv;
    if (!is_cash(item, before[POT_WALLET]) || phone_game_write(item + 0x18, &want, 8) != PHONE_GAME_OK) return 0;
    enum game_code c = pots(after, &inv); int good = c == G_OK && after[POT_WALLET] == want;
    for (int i = POT_BANK; i < NPOTS; i++) good &= after[i] == before[i];
    if (good) return 1;
    if (!rd(item + 0x18, &now, 8) && now == want) phone_game_write(item + 0x18, &before[POT_WALLET], 8);
    phone_log("not the wallet (%d, %lld): put back", c, (long long)(c == G_OK ? after[POT_WALLET] : -1));
    return c == G_OK ? 0 : -1;
}
void *pay_run(void *arg) {
    struct pay_job *j = arg; int64_t before[NPOTS]; uint64_t inventory; static uint64_t item; static int pid; double t0 = phone_now(); int got = 0;
    j->wallet = 0; snprintf(j->why, sizeof j->why, "The game wasn't ready");
    if ((j->code = setup()) != G_OK || (j->code = pots(before, &inventory)) != G_OK) return NULL;
    j->wallet = j->was = before[POT_WALLET]; j->bank = before[POT_BANK] + before[POT_BANK2]; snprintf(j->why, sizeof j->why, "OK");
    if (!j->change) return NULL;
    int64_t want = j->wallet + j->change;
    snprintf(j->why, sizeof j->why, "Wallet %lld, change %lld", (long long)j->wallet, (long long)j->change);
    if (j->wallet <= 0) { j->code = G_EMPTY; return NULL; }
    if (want <= 0) { j->code = G_POOR; return NULL; }                  // (leave a dollar: the game drops an empty wallet)
    if (j->change > 0 && want > WALLET_MAX) { j->code = G_FULL; return NULL; }
    if (pid == g_pid && item) got = try_wallet(item, want, before);
    if (!got) {
        item = 0; pid = g_pid; find_wallets(inventory, j->wallet);
        for (int i = 0; i < g_nfits && !got && !phone_job_cancelled(); i++) if ((got = try_wallet(g_fit[i], want, before)) == 1) item = g_fit[i];
        snprintf(j->why, sizeof j->why, "%d of %d places fit, %.0f s", g_nfits, g_looked, phone_now() - t0);
    }
    if (got != 1) { j->code = phone_job_cancelled() ? G_CANCELLED : got < 0 ? G_AWAY : g_nfits ? G_UNDONE : G_NOT_FOUND; return NULL; }
    phone_log("wallet: %lld -> %lld in %.1f s", (long long)j->wallet, (long long)want, phone_now() - t0);
    snprintf(j->why, sizeof j->why, "Paid in %.1f s", phone_now() - t0);
    j->wallet = want;
    return NULL;
}

// ---- the place, the waypoint, the police ----
void *place_read(void *arg) {
    struct place_job *j = arg; uint8_t e[0xa0]; int16_t s[2]; float f[2];
    if ((j->code = ready()) != G_OK || (j->code = player(e)) != G_OK) return NULL;
    memcpy(f, e + 0x50, 8); memcpy(&j->at.x, e + 0x70, 12); memcpy(s, e + 0x7c, 4);
    j->at.x += 32.0f * s[0]; j->at.y += 32.0f * s[1]; j->at.heading = atan2f(-f[0], f[1]);
    if (!(fabsf(j->at.x) < 32768 && fabsf(j->at.y) < 32768 && fabsf(j->at.z) < 32768)) j->code = G_NOT_READY;
    return NULL;
}
void *way_run(void *arg) {
    struct way_job *j = arg; uint64_t a[4] = {0}, r[3]; uint8_t b[4]; static const uint8_t start[4] = {0x55, 0x48, 0x89, 0xe5};
    if ((j->code = ready()) != G_OK) return NULL;
    if (rd(N_WAYPOINT, b, 4) || memcmp(b, start, 4)) { j->code = G_WRONG_GAME; return NULL; }
    memcpy(&a[0], &j->to.x, 4); memcpy(&a[1], &j->to.y, 4); memcpy(&a[2], &j->to.z, 4);
    j->code = native_code(phone_native(N_WAYPOINT, a, 4, r, PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME));
    return NULL;
}
void *stars_run(void *arg) {
    struct stars_job *j = arg; uint64_t a[3] = {0}, r[3] = {0}, id = phone_sym("PLAYER_PED_ID"); uint8_t b[4]; static const uint8_t start[4] = {0x55, 0x48, 0x89, 0xe5};
    if ((j->code = ready()) != G_OK) return NULL;
    if (!id || rd(N_WANTED, b, 4) || memcmp(b, start, 4)) { j->code = G_WRONG_GAME; return NULL; }
    if ((j->code = native_code(phone_native(id, NULL, 0, r, PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME))) != G_OK) return NULL;
    if (!r[0] && !r[1]) { j->code = G_NOT_READY; return NULL; }
    a[0] = r[0]; a[1] = r[1]; a[2] = (uint64_t)j->stars;
    j->code = native_code(phone_native(N_WANTED, a, 3, r, PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME));
    return NULL;
}
void *courier_run(void *arg) {
    struct courier_job *j = arg; int64_t pot[NPOTS]; uint64_t inv, a[3] = {j->a, j->b, (uint64_t)j->sum}, r[3] = {0}; uint8_t b[4]; static const uint8_t start[4] = {0x55, 0x48, 0x89, 0xe5};
    j->has = -1;
    if ((j->code = setup()) != G_OK || (j->code = pots(pot, &inv)) != G_OK) return NULL;
    j->wallet = pot[POT_WALLET];
    if (j->look || (!j->a && !j->b) || (j->before >= 0 && j->wallet >= j->before + j->sum)) return NULL;      // (they paid: don't fill their pockets again)
    if (rd(N_SET_MONEY, b, 4) || memcmp(b, start, 4)) { j->code = G_WRONG_GAME; return NULL; }
    if ((j->code = native_code(phone_native(N_SET_MONEY, a, 3, r, PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME))) != G_OK) return NULL;
    if (!rd(N_SET_LOOT, b, 4) && !memcmp(b, start, 4)) phone_native(N_SET_LOOT, a, 3, r, PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME);
    if (!rd(N_GET_MONEY, b, 4) && !memcmp(b, start, 4) && !phone_native(N_GET_MONEY, a, 2, r, PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME)) j->has = (int)(uint32_t)r[0];
    return NULL;
}
