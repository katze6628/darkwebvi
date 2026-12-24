// Runs the app against a small stand-in for the game: money.c, app.c and the cave's real bytes are unchanged. It shows
// the app's own logic holds, not that the addresses are right: only a console can.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "phone_desktop.h"
#include "app_gen.h"
#include "proto.h"
#include "../cave/cave.h"
#include <math.h>
#include "../aftermath.h"
#include "../family.h"
#include "../market.h"
#include "../memory.h"
#include "../spots.h"
#include "../words.h"
typedef uint64_t u64;
struct ctx { u64 *a, *r; int n; };
static uint8_t *const PED = (uint8_t *)0x20000000, *const CODE = (uint8_t *)0x20010000, *const HEAP = (uint8_t *)0x30000000;
#define INV  (HEAP + 0x100)
#define ITEM(i) (HEAP + 0x20000 + (i) * 0x80)       // 0 wallet 1 bank 2 bank2 3 stash 4.. others
static u64 comp[8]; static int writes, no_inv, deaf, away;
static int64_t *qty(int i) { return (int64_t *)(ITEM(i) + 0x18); }
static u64 f_component(uint32_t h) { assert(h == 0x60005); return no_inv ? 0 : (u64)comp; }
static u64 f_amount(u64 inv, uint32_t item, uint32_t pot) {
    assert(inv == (u64)INV && item == 0x7c407083); if (deaf && pot == 0x96f2de61) return 6250;
    return (u64)*qty(pot == 0x96f2de61 ? 0 : pot == 0x545aa73a ? 1 : pot == 0x3cc9bcdc ? 2 : pot == 0xa1768710 ? 3 : (assert(0), 0)); }
// the people: 1 is the player, 2.. are others
static struct { int gone, dead, in_car, by, animal, girl, seated, seat, cuffed, calm, awake, money; uint32_t pose; } P[64]; static int carries, fights, lost, asked;
static void n_id(struct ctx *c) { c->r[0] = 0x1001; c->r[1] = 7; }
static int who(struct ctx *c) { assert(c->n == 2 && (c->a[0] >> 12) == 1 && c->a[1] == 7); asked++; int i = (int)c->a[0] & 0xfff; assert(i && i < 64); return i; }
static void give(struct ctx *c, int i) { c->r[0] = i ? 0x1000 + (u64)i : 0; c->r[1] = i ? 7 : 0; }
static void n_carries(struct ctx *c) { assert(who(c) == 1); give(c, lost ? 0 : carries); }
static void n_fights(struct ctx *c) { assert(who(c) == 1); give(c, fights); }
static void n_carrier(struct ctx *c) { give(c, P[who(c)].by); }
#define YES(name, what) static void name(struct ctx *c) { int i = who(c); c->r[0] = 0xabcdef00u | (u64)!!(what); }
YES(n_exists, !P[i].gone) YES(n_dead, P[i].dead) YES(n_car, P[i].in_car) YES(n_ped, i != 60) YES(n_human, !P[i].animal) YES(n_male, !P[i].girl) YES(n_out, i > 1)
static void map(u64 at, size_t n) { for (u64 p = at & ~0xfffull; p < at + n; p += 0x1000) mmap((void *)p, 0x1000, 7, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0); }
static int mapped(u64 a, uint32_t n) { return (a >= 0x20000000 && a + n <= 0x20012000) || (a >= 0x30000000 && a + n <= 0x30040000); }
static u64 ped_ptr;
static void crowd(void);
static int g_read(uint64_t at, void *b, uint32_t n) {
    if (at == 0xe0ece80) { crowd(); u64 v = 0x50000000; memcpy(b, &v, 8); return PHONE_GAME_OK; }
    if (at >= 0x50000000 && at + n <= 0x5000a000) { if (n == 0xa0) crowd(); memcpy(b, (void *)at, n); return PHONE_GAME_OK; }
    static const uint8_t C[24] = {0x89,0xf8,0x25,0,0,0x3e,0,0x3d,0,0,6,0,0x75,0x3a,0x81,0xe7,0xff,0xff,1,0,0x0f,0xaf,0x3d,0xd1}, A[24] = {0x55,0x48,0x89,0xe5,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0x48,0x81,0xec,0x48,1,0,0,0x4c,0x8b,0x2d,0x5d};
    if (at == 0x1edff60) memcpy(b, C, n); else if (at == 0x1eddb30) memcpy(b, A, n); else if ((at >> 16) == 0x711 || (at >> 16) == 0x6ec || (at >> 16) == 0x6ed || (at >> 16) == 0xc9 || (at >> 16) == 0x707 || (at >> 16) == 0x701 || (at >> 16) == 0x717 || (at >> 16) == 0x6f6 || (at >> 16) == 0x6fb || (at >> 16) == 0x6fc || (at >> 16) == 0x714 || (at >> 16) == 0x713 || (at >> 16) == 0x712 || (at >> 16) == 0x6f4 || (at >> 16) == 0x6ee || (at >> 16) == 0x6ef || (at >> 16) == 0x719 || (at >> 16) == 0x6f1 || (at >> 16) == 0x6f5 || (at >> 16) == 0x6f7 || (at >> 16) == 0x6f2 || (at >> 16) == 0x703 || (at >> 16) == 0x704 || (at >> 16) == 0x705 || (at >> 16) == 0x706 || (at >= 0x40000000 && at + n <= 0x40010000) || at == (u64)&ped_ptr || mapped(at, n)) memcpy(b, (void *)at, n); else return PHONE_GAME_FAULT;
    return PHONE_GAME_OK; }
static int g_write(uint64_t at, const void *b, uint32_t n) { if (at >= 0x40000000 && at < 0x40010000) assert(n == 4); else { assert((n == 8 || at >= (u64)HEAP + 0x3f000) && at >= (u64)HEAP && at < (u64)HEAP + 0x40000); writes += at < (u64)HEAP + 0x3f000; } memcpy((void *)at, b, n); return PHONE_GAME_OK; }
static int g_native(uint64_t fn, const uint64_t *a, int n, uint64_t r[3], unsigned f) {
    u64 x[16] = {0}; if (away && !(f & PHONE_NATIVE_ANY_TIME)) return PHONE_NATIVE_TIMEOUT;
    if (a) memcpy(x, a, n * 8);
    struct ctx c = {x, r, n}; ((void (*)(struct ctx *))fn)(&c); return PHONE_NATIVE_OK; }
uint64_t __wrap_phone_code_alloc(const char *t, uint32_t n, uint64_t w) { return (u64)CODE; }
int __wrap_phone_code_status(void) { return PH_CODE_OK; }
int __wrap_phone_code_write(const char *t, uint32_t o, const void *b, uint32_t n, const void *old) { memcpy(CODE + o, b, n); return PH_CODE_OK; }
uint64_t __wrap_phone_sym(const char *n) { return !strcmp(n, "PLAYER_PED_PTR") ? (u64)&ped_ptr : !strcmp(n, "PLAYER_PED_ID") ? 0x707c1d0 : 0; }
int __wrap_phone_syms_ready(void) { return 1; }
static const struct desktop_screen *S;
static void settle(void) { for (int i = 0; i < 3; i++) { desktop_advance(1600); assert(!desktop_wait_jobs(9000)); desktop_advance(400); } }
static void function(u64 at, void *fn) { uint8_t b[] = {0x55, 0x48, 0x89, 0xe5, 0x5d, 0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0}; memcpy(b + 7, &fn, 8); map(at, 32); memcpy((void *)at, b, sizeof b); }
static void item(int i, int64_t q, uint32_t what) { u64 kind = (u64)HEAP + 0x30000 + i * 0x40; memcpy(ITEM(i) + 0x18, &q, 8); memcpy(ITEM(i) + 0x38, &kind, 8); memcpy((void *)(kind + 8), &what, 4); }
static int row_of(const char *t) { for (int i = 0; i < S->row_count; i++) if (!strncmp(S->rows[i].title, t, strlen(t))) return i; return -1; }
static const char *val(const char *t) { int r = row_of(t); assert(r >= 0); return S->rows[r].subtitle; }
static void pick(const char *t) { desktop_advance(500); int r = row_of(t); if (r < 0) printf("no row \"%s\"\n", t); assert(r >= 0); desktop_event(PHONE_EV_ROW_FOCUS(r)); desktop_event(PHONE_EV_ROW(r)); settle(); }
static void back(void) { desktop_advance(700); desktop_event(PHONE_EV_PAGE(0)); settle(); }
static int says(const char *t) { if (strstr(S->texts[TXT_STATUS], t)) return 1; printf("status \"%s\", wanted \"%s\"\n", S->texts[TXT_STATUS], t); return 0; }
extern int fake_no_room, fake_vans, fake_gone; extern uint64_t fake_model; extern struct place_ { float x, y, z, fx, fy; } fake_car, fake_me;
static long later; long __real_time(long *); long __wrap_time(long *p) { long v = __real_time(NULL) + later; if (p) *p = v; return v; }
int __real_usleep(unsigned); int __wrap_usleep(unsigned us) { return __real_usleep(us / 400); }      // (the app waits for people to walk; the test doesn't)
static int next_to, driver, arrests, hands, pools, aiming, armed = 1, off_to_side, bag_near, attached, detached, frozen[64], still[64], mine[64], swap, no_back, walked, strolls, storm, wanders, stubborn, no_car;
static int ped(const u64 *a) { assert((a[0] >> 12) == 1 && a[1] == 7); return (int)a[0] & 0xfff; }
static float obj[2]; static void n_where(struct ctx *c) { if (c->a[0] == 0x1000 + 63) { float q[3] = {obj[0], obj[1], 5}; memcpy(c->r, q, 12); return; } assert(c->n == 3 && c->a[2] == 1); if (c->a[1] == 9) { float q[3] = {fake_car.x, 600, 20}; memcpy(c->r, q, 12); return; } float p[3] = {ped(c->a) == 1 ? 500 : 501, 600, 20}; memcpy(c->r, p, 12); }
static uint8_t *const CROWD = (uint8_t *)0x50000000;
static void crowd(void) {       // the game's list of people, as it is now: whoever is next to you, and someone down the street
    float me[2]; int16_t s[2]; memcpy(me, PED + 0x70, 8); memcpy(s, PED + 0x7c, 4); memset(CROWD + 0x1000, 0, 0x9000); u64 obj = (u64)CROWD + 0x2000, st = (u64)CROWD + 0x1000; uint32_t size = 0x100, n = 64, mask = 0x1ffff;
    memcpy(CROWD, &obj, 8); memcpy(CROWD + 8, &size, 4); memcpy(CROWD + 12, &n, 4); memcpy(CROWD + 0x20, &st, 8); memcpy(CROWD + 0x28, &mask, 4);
    for (int k = 0; k < 2; k++) { int i = k ? driver : next_to; if (!i) continue; uint8_t *e = CROWD + 0x2000 + i * 0x100; float p[3] = {me[0] + (k ? 3 : off_to_side ? 1.5f : 0.05f), me[1] + (k ? 20 : 2 - 0.5f + walked), 20}; memcpy(p + 2, PED + 0x78, 4); uint32_t id = 0x60000 | (uint32_t)i;
        ((uint32_t *)st)[i] = 0x3ffff; e[0x30] = 3; memcpy(e + 0x70, p, 12); memcpy(e + 0x7c, s, 4); memcpy(e + 0x9c, &id, 4); }
}
static void f_ref(uint8_t *e, u64 *ref, int how) { assert(how == 2 && e >= CROWD + 0x2000); ref[0] = 0x1000 + (u64)(e - CROWD - 0x2000) / 0x100; ref[1] = 7; }
static void n_aims(struct ctx *c) { assert(c->n == 1 && !c->a[0]); c->r[0] = aiming; }
static void n_armed(struct ctx *c) { assert(c->n == 3 && ped(c->a) == 1 && c->a[2] == 4); c->r[0] = armed; }
static void n_object(struct ctx *c) { float m; assert(c->n == 6 && !c->a[4] && !c->a[5]); memcpy(&m, &c->a[2], 4); assert(m == 40 || m == 60); if (bag_near && c->a[3] == 0x1BE83B68E17C94DCull) { c->r[0] = 0x1000 + 63; c->r[1] = 7; } }
static void n_bone(struct ctx *c) { assert(c->n == 3 && (c->a[2] == 0x34c53e77 || ped(c->a) == 1)); c->r[0] = 12; }
static float bag_at, bag_turn;
static void n_attach(struct ctx *c) { assert(c->n == 14 && ped(c->a) == 63 && c->a[4] == 12 && c->a[12] == 1 && c->a[13] == 2); memcpy(&bag_at, &c->a[5], 4); memcpy(&bag_turn, (uint8_t *)&c->a[7] + 4, 4); attached++; }
static void n_detach(struct ctx *c) { assert(c->n == 4 && ped(c->a) == 63); detached++; }
static void n_seated(struct ctx *c) { assert(c->n == 4 || c->n == 5); c->r[0] = P[ped(c->a)].seated; }
static void n_wake(struct ctx *c) { assert(c->n == 2); P[ped(c->a)].awake = 1; }
static void n_keep(struct ctx *c) { assert(c->n == 3); ped(c->a); }
static void n_still(struct ctx *c) { assert(c->n == 3 && c->a[2] == 0xffffffff); still[ped(c->a)]++; }
static void n_freeze(struct ctx *c) { assert(c->n == 3); frozen[ped(c->a)] = (int)c->a[2]; }
static void n_ours(struct ctx *c) { assert(c->n == 4 && c->a[2] == 1 && c->a[3] == 1 && ped(c->a) > 1); mine[ped(c->a)]++; }
static void n_goto(struct ctx *c) { assert(c->n == 7 && ped(c->a) == 1 && ped(c->a + 2) > 1 && c->a[4] == 9000); strolls++; walked = 0; }
static void n_flag(struct ctx *c) { assert(c->n == 4 && (c->a[2] == 215 || c->a[2] == 51) && c->a[3] == 1); ped(c->a); }
static void n_flee(struct ctx *c) { assert(c->n == 4 && !c->a[2] && !c->a[3]); ped(c->a); }
static int looks, look_dead, voices, voice_has, sweats; static uint32_t saying; static float sweat_; static uint32_t joaat(const char *s) { uint32_t x = 0; for (; *s; s++) { x += (uint8_t)*s; x += x << 10; x ^= x >> 6; } return x; }
static void n_look(struct ctx *c) { assert(c->n == 8 && ped(c->a) > 1 && ped(c->a + 2) == 1 && c->a[4] == 12000 && c->a[5] <= 1 && c->a[6] >= 2 && c->a[6] <= 3); looks++; }
static void n_looking(struct ctx *c) { assert(c->n == 2 && ped(c->a) > 1); c->r[0] = looks && !look_dead ? 2 : 0; }
static void n_speak(struct ctx *c) { assert(c->n == 3 && ped(c->a) > 1); u64 *q = (u64 *)c->a[2]; assert(!((u64)q & 15) && !q[0] && !q[1] && q[3] == 0xa7d938a5ffffffffull && q[4] == 0x400000000ull && q[5] == 2 && !q[6] && !q[7] && q[8] == 0x0001010100000002ull); voices++; saying = (voice_has == 1 && q[2] == joaat("generic_shocked_med")) || (voice_has == 2 && q[2] == joaat("greet_friendly")) ? (uint32_t)q[2] : 0; c->r[0] = 1; }
static void n_speaking(struct ctx *c) { assert(c->n == 2 && ped(c->a) > 1); c->r[0] = saying; }
static void n_sweat(struct ctx *c) { uint32_t b = (uint32_t)c->a[2]; assert(c->n == 3 && ped(c->a) > 1); memcpy(&sweat_, &b, 4); sweats++; }
static void n_sweats(struct ctx *c) { assert(c->n == 2); memcpy(c->r, &sweat_, 4); }
static void n_calm(struct ctx *c) { assert(c->n == 3); P[ped(c->a)].calm = (int)c->a[2]; }
static void n_stop(struct ctx *c) { assert(c->n == 3 && !c->a[2]); P[ped(c->a)].pose = 0; }
static void n_bind(struct ctx *c) { assert(c->n == 4 && c->a[2] == 1 && !c->a[3]); ped(c->a); }
static void n_cuff(struct ctx *c) { assert(c->n == 2); P[ped(c->a)].cuffed = 1; arrests++; }
static void n_cuffed(struct ctx *c) { c->r[0] = P[ped(c->a)].cuffed; }
static void n_enter(struct ctx *c) { assert(c->n == 8 && c->a[3] == 9 && c->a[4] == 0xffffffff && c->a[5] == (no_back ? 0 : 2) && c->a[6] == 0x3f800000); int i = ped(c->a); if (!stubborn) { P[i].seated = 1; P[i].seat = swap ? 0 : (int)c->a[5]; P[i].by = 0; if (swap && driver) P[driver].seated = 0; swap = 0; } }
static void n_free(struct ctx *c) { assert(c->n == 3 && c->a[1] == 9 && (int)c->a[2] >= 1); c->r[0] = !no_back && c->a[2] <= 2; }
static void n_seats(struct ctx *c) { assert(c->n == 2 && c->a[1] == 9); c->r[0] = no_back ? 1 : 3; }
static void n_sits(struct ctx *c) { assert(c->n == 3 && c->a[1] == 9); for (int i = 2; i < 60; i++) if (P[i].seated && P[i].seat == (int32_t)c->a[2] && (i == driver || i == next_to)) { c->r[0] = 0x1000 + (u64)i; c->r[1] = 7; } }
static void n_seat(struct ctx *c) { assert(c->n == 5 && c->a[3] == 9); int i = ped(c->a); P[i].seated = 1; P[i].seat = (int32_t)c->a[4]; }
static void n_leave(struct ctx *c) { assert(c->n == 4); P[ped(c->a)].seated = 0; }
static void n_engine(struct ctx *c) { assert(c->n == 5 && c->a[1] == 9 && c->a[2] == 1); }
static void n_wander(struct ctx *c) { assert(c->n == 7 && c->a[3] == 9 && c->a[4] == 0x41800000 && c->a[5] == 0x104083 && ped(c->a) == driver); wanders++; }
static int inside; static void n_mycar(struct ctx *c) { assert(c->n == 3 && c->a[2] <= 1); int y = inside || (c->a[2] && !no_car); c->r[0] = y ? 0x3000 : 0; c->r[1] = y ? 9 : 0; }
static void n_pose(struct ctx *c) { assert(c->n == 8 && c->a[3] == 0xffffffff && c->a[4] <= 1 && c->a[2] > 100); int i = ped(c->a); P[i].pose = (uint32_t)c->a[2]; if (c->a[2] == 0x0eac458d && !c->a[4]) still[i]++; }
static void n_hands(struct ctx *c) { assert(c->n == 7 && ped(c->a + 3) == 1); P[ped(c->a)].pose = 1; hands++; }
static void n_blood(struct ctx *c) { assert(c->n == 2); ped(c->a); }
static void n_pool(struct ctx *c) { float p[3]; assert(c->n == 3); memcpy(p, c->a, 12); assert(p[0] == 501 && p[1] == 600 && p[2] == 20); pools++; }
static void n_clock(struct ctx *c) { assert(c->n == 4 && (!c->a[0] || c->a[0] == 8)); }
static void n_weather(struct ctx *c) { assert(c->n == 7 && c->a[1] == 1); storm = (int)c->a[2]; }
static int ways, stars_, copped; static float way_[3];
static void n_way(struct ctx *c) { assert(c->n == 4 && !c->a[3]); for (int i = 0; i < 3; i++) memcpy(way_ + i, &c->a[i], 4); ways++; }
static void n_stars(struct ctx *c) { assert(c->n == 3 && c->a[0] == 0x1001 && c->a[1] == 7 && c->a[2] >= 1 && c->a[2] <= 5); stars_ = (int)c->a[2]; copped++; }
static void at(float x, float y, float z) { int16_t s[2] = {(int16_t)(x / 32), (int16_t)(y / 32)}; float f[3] = {x - 32 * s[0], y - 32 * s[1], z}; memcpy(PED + 0x70, f, 12); memcpy(PED + 0x7c, s, 4); settle(); }
static void to_drop(void) { at(way_[0] + 5, way_[1], way_[2]); }
static void walk(void) { at(way_[0] + 80, way_[1], way_[2]); }
static void carry(int i) { carries = i; P[i].by = 1; P[i].in_car = 0; settle(); }
static void stow(int i) { carries = 0; P[i].by = 0; P[i].in_car = 1; settle(); }
static void put(int i) { carries = 0; P[i].by = 0; P[i].in_car = 0; settle(); }
static void wait_s(int s) { while (s > 0) { desktop_advance(1000); assert(!desktop_wait_jobs(9000)); s--; } settle(); }
static void home(void) { for (int i = 0; i < 4 && row_of("How it") < 0; i++) back(); assert(row_of("How it") > 0); }
static void open_(int i) { carry(i); stow(i); home(); assert(!strcmp(S->rows[0].subtitle, P[i].dead ? "Dead, in your trunk" : "In your trunk")); desktop_event(PHONE_EV_ROW(0)); settle(); assert(row_of("Where") == 0); }
static void pockets(int64_t v) { *qty(0) = v; *qty(4) = v; }
// a second life: this runs in a process of its own, with the files the first one left
static int again(const char *how) {
    desktop_start(); S = desktop_screen(); desktop_caps(PH_CAP_EXT | PH_CAP_ROWS | PH_CAP_SHOWN | PH_CAP_NATIVE); desktop_phone(1, 1, 1); settle(); assert(row_of("Nobody") == 0);
    desktop_game_calls((struct desktop_game_calls){g_read, g_write, g_native}); memset(P, 0, sizeof P); at(-900, 300, 5); desktop_game(!strcmp(how, "same") ? 4 : 5, "01.002.001"); settle();
    if (!strcmp(how, "same")) {
        assert(row_of("Nobody") < 0 && !strcmp(S->rows[0].subtitle, "Tied up") && says("You still have")); desktop_event(PHONE_EV_ROW(0)); settle(); if (row_of("Call the family") > 0) pick("Call the family"); wait_s(21); assert(row_of("You asked") < 0); home(); desktop_event(PHONE_EV_ROW(0)); settle();
        pick("Who is missing"); int asked_ = 0, called = 0; for (int i = 0; i < S->row_count; i++) { asked_ += !!strstr(S->rows[i].title, "You asked for $"); called += !!strstr(S->rows[i].title, "You called"); } assert(asked_ == 1 && called == 1 && S->row_count <= 32); back(); assert(row_of("Who is missing") > 0);
    } else if (!strcmp(how, "other")) {
        assert(row_of("Nobody") == 0 && says("got away")); pick("What became"); assert(!strcmp(S->rows[0].subtitle, "Came back")); desktop_event(PHONE_EV_ROW(0)); settle(); pick("Who they left"); { int k = 0; for (int i = 0; i < S->row_count; i++) k += !!strstr(S->rows[i].title, "the way back alone"); assert(k == 1); } back(); assert(row_of("Who they left") > 0);
    } else if (!strcmp(how, "money")) { assert(row_of("Or straight") < 0); wait_s(20); assert(!strcmp(val("Or straight"), "$2,500")); }
    else {                                                // sold.txt from 0.7.0
        pick("What became"); assert(S->row_count == 2 && !strcmp(S->rows[0].subtitle, "Back home")); desktop_event(PHONE_EV_ROW(0)); settle(); pick("Who they left"); assert(strstr(S->rows[0].title, ", brother") && row_of("Day 1.  Ray didn't") > 0); wait_s(3); FILE *f = fopen("families.txt", "r"); assert(f); fclose(f);
    }
    printf("again, %s: ok\n", how); return 0;
}
static void copy(const char *a, const char *b) { char c[9000]; size_t n; FILE *f = fopen(a, "r"), *g = fopen(b, "w"); assert(f && g); while ((n = fread(c, 1, sizeof c, f))) fwrite(c, 1, n, g); fclose(f); fclose(g); }
int main(int argc, char **argv) {
    // ---- the families alone: every one comes by, every talk ends, and nobody pays more than they have ----
    setvbuf(stdout, NULL, _IONBF, 0); if (argc > 1) goto world;
    { int seen[NKINDS] = {0}, traps = 0, deals = 0, off = 0, cops = 0;
      for (uint32_t s = 1; s < 4000; s++) for (int first = 500; first <= 10000; first *= 2) {
        struct deal d; deal_start(&d, s * 2654435761u); seen[d.kind]++; int n = 0, worth = d.worth; assert(d.state == D_NEW && (d.kind == COLD) == !d.worth);
        if (s & 1) { deal_talk(&d); deal_answer(&d); assert(d.state == D_TALKING && d.talked && d.worth >= worth); worth = d.worth; }
        if (s % 7 == 0) { deal_photo(&d, s & 1); deal_answer(&d); assert(d.seen && d.state == D_TALKING && d.worth >= worth); worth = d.worth; }
        if (s % 3 == 0) { deal_threaten(&d); deal_answer(&d); assert(d.threatened && (d.state == D_TALKING || (d.state == D_OFF && d.kind != COLD))); if (d.state == D_OFF) { cops++; continue; } worth = d.worth; }
        for (deal_ask(&d, first); n < 20; n++) { int w = deal_wait(&d); assert(w >= 8 && w <= 20); deal_answer(&d); assert(d.state != D_WAITING && d.line[0] && strlen(d.line) < 48); if (d.state != D_TALKING) break; assert(d.offer <= worth); deal_ask(&d, d.offer && n > 2 ? d.offer : first); }
        assert(n < 20 && (d.state == D_AGREED || d.state == D_OFF)); if (d.state == D_AGREED) { assert(d.kind != COLD && d.asked > 0 && d.asked <= worth); deals++; traps += d.trap; } else off++; }
      for (int i = 0; i < NKINDS; i++) assert(seen[i] > 500);
      assert(traps && deals > off && cops); printf("families: %d deals, %d not, %d tricks, %d to the police after a threat\n", deals, off, traps, cops); }
    // ---- the auctions alone: only adults, bids only go up, nobody bids against themselves or over their most ----
    { long sum = 0; int n = 0, scams = 0, lo = 1 << 30, hi = 0, young = 999, old = 0;
      for (uint32_t s = 0; s < 20000; s++) {
        struct person p; person_make(&p, s * 2654435761u, s & 1); assert(p.age >= 21 && p.age < 75 && p.kg > 40 && p.kg < 160 && p.cm > 150 && p.cm < 195 && p.eyes < NEYES && p.shape < NSHAPES && p.blood < 8 && p.job < 10 && JOB[p.job]);
        if (p.age < young) young = p.age;
        if (p.age > old) old = p.age;
        struct auction a; auction_people(&a, &p, s * 48271u, s & 2);
        for (int i = 0; i < NBIDDERS; i++) for (int k = 0; k < i; k++) assert(a.b[i].who != a.b[k].who);
        int last = 0, top = -1, k = 0; for (; k < 200; k++) { int w = auction_wait(&a); assert(w >= 4 && w <= 11); w = auction_step(&a); if (w < 0) break; assert(w != top && a.top == w && a.amount > last && a.amount <= a.b[w].most && a.b[w].rating >= 1 && a.b[w].rating <= 5 && a.nbids <= NBIDS && a.bid[0].amount == a.amount && strlen(bidder_line(&a, w)) < 48); last = a.amount; top = w; }
        assert(k < 200); { assert(top >= 0); sum += last; n++; scams += a.b[top].scam; if (last < lo) lo = last; if (last > hi) hi = last; } }
      printf("auctions: $%ld each, $%d to $%d, %d%% scams, ages %d to %d\n", sum / n, lo, hi, scams * 100 / n, young, old); assert(hi < 20000); }
    // ---- the stories alone: they fit, nothing's left open, and every ending comes by ----
    { int ends[2] = {0}, tips[2] = {0}; size_t most = 0;
      for (uint32_t s = 1; s < 6000; s++) { static const char *const WHO[] = {"SwampCult", "IslandHunts", "BloodCEO", "CallCenter9", "Their brother"}; struct sale q = {.seed = s * 2654435761u, .age = 30, .male = s & 1, .home = s % 5 == 4 ? 1 + (int)(s / 5 % 3) : 0, .tipped = s % 3 == 0, .when = 1000}; strcpy(q.name, "Brenda Castillo"); strcpy(q.to, WHO[s % 5]);
        assert(stages_by(&q, 1000) == 0 && stages_by(&q, 1000 + 61) == 1 && stages_by(&q, 1000 + 30 * 60) == STAGES);
        for (int i = 0; i < STAGES; i++) { char b[256]; story(&q, i, b, sizeof b); size_t n = strlen(b); assert(n > 20 && n < 200 && !strchr(b, '$')); if (n > most) most = n; q.told = i + 1; assert(*fate_of(&q)); }
        if (!q.home) { if (q.tipped) tips[saved(&q)]++; else ends[saved(&q)]++; } }
      printf("stories: %zu at the longest; found alive %d of %d, after a tip %d of %d\n", most, ends[1], ends[0] + ends[1], tips[1], tips[0] + tips[1]); assert(ends[0] && ends[1] && tips[0] && tips[1] > tips[0]); }
    // ---- the families alone: whole, everyone an adult, never two the same way, and money doesn't make them stronger ----
    { static struct household h, g, all[3], back_[3], cur; int ties[NTIES] = {0}, cope[2][2] = {{0}}, kids = 0, looks[4096] = {0}, kinds = 0; char b[256], x[EXTRA];
      for (uint32_t s = 1; s < 30000; s++) {
        uint32_t seed = s * 2654435761u; struct deal d; deal_start(&d, DEAL_SEED(seed)); struct person p; person_make(&p, seed ^ 0x51ed270bu, s & 1); int need = family_needs(seed, p.age);
        household_make(&h, seed, "Brenda Castillo", p.age, s & 1, d.kind, need, -1); household_make(&g, seed, "Brenda Castillo", p.age, s & 1, d.kind, need, -1); assert(!memcmp(&h, &g, sizeof h) && household_ok(&h) && h.nkin >= 2);
        for (int i = 0; i < h.nkin; i++) { struct kin *k = &h.kin[i]; ties[k->tie]++; assert(k->age >= 21 && k->age < 100 && strcmp(k->name, "Brenda") && *tie_word(&h, i)); if (k->tie == T_MOTHER || k->tie == T_FATHER) assert(k->age - p.age >= 20); if (k->tie == T_CHILD) assert(p.age - k->age >= 22); for (int j = 0; j < i; j++) assert(strcmp(k->name, h.kin[j].name)); }
        if (need & NEED_MOTHER) { int y = 0; for (int i = 0; i < h.nkin; i++) y |= h.kin[i].tie == T_MOTHER; assert(y); }
        if (need & NEED_GIRL) assert(h.girl);
        if (need & NEED_TWO) assert(h.girl && h.boy);
        kids += h.girl || h.boy; assert((!h.girl && !h.boy) || p.age >= 28); assert((d.kind == COLD) == !!(need & NEED_COLD) && (d.kind != POOR || h.means <= 25));
        for (int i = 0; i < ABOUT; i++) { household_about(&h, i, b, sizeof b); assert(strlen(b) > 20 && strlen(b) < 190 && !strchr(b, '$')); }
        cope[h.means >= 50][h.resilience >= 50]++;
        remember(&h, M_TAKEN, 0, 1000); static const uint8_t DO[] = {M_CALLED, M_ASKED, M_NO, M_HEARD, M_THREAT, M_HURT, M_HUNGUP, M_POLICE, M_SOLD}; for (unsigned i = 0; i < sizeof DO; i++) remember(&h, DO[i], 5000, 1000 + 1200 * (long)i);
        assert(household_ok(&h) && h.outcome == O_SOLD && day_of(&h, h.ended) == 3); int fear = 0; unsigned look = 7; for (int i = 0; i < h.nkin; i++) { fear += h.kin[i].fear + h.kin[i].anger; for (const char *q = kin_now(&h, i); *q; q++) look = look * 31 + (unsigned char)*q; assert(strlen(kin_now(&h, i)) < 24); } assert(fear > 0); if (!looks[look % 4096]++) kinds++;
        for (int i = 0; i < h.nmoments; i++) { moment_text(&h, &h.moment[i], b, sizeof b); assert(!strncmp(b, "Day ", 4) && strlen(b) < 56 && !strstr(b, "$N") && !strstr(b, "$A") && !strstr(b, "$m")); }
        for (int i = 0; i < 200; i++) remember(&h, i & 1 ? M_ASKED : M_NO, 500, 20000 + i);
        assert(h.nmoments == MOMENTS && h.moment[0].what == M_TAKEN && household_ok(&h)); { int hurt = 0, gone = 0; for (int i = 0; i < MOMENTS; i++) { hurt |= h.moment[i].what == M_HURT; gone |= h.moment[i].what == M_SOLD; } assert(hurt && gone); }
        if (s < 4) all[s - 1] = h; }
      for (int i = 0; i < NTIES; i++) assert(ties[i] > 500);
      assert(kids > 1000 && kinds > 60); { int poor = cope[0][1] * 100 / (cope[0][0] + cope[0][1]), rich = cope[1][1] * 100 / (cope[1][0] + cope[1][1]); assert(abs(poor - rich) < 4); printf("households: %d ways they end up, %d%% of the poor and %d%% of the rich cope well\n", kinds, poor, rich); }
      // written and read back the same; cut off anywhere, or nonsense in it: what's whole is kept and nothing breaks; a later version is put aside
      remove("families.txt"); assert(memory_load(".", back_, 3, &cur, x) == 0 && !cur.seed); assert(memory_save(".", all, 2, &all[2], "X\tcase\t1\n") && memory_load(".", back_, 3, &cur, x) == 2 && !memcmp(all, back_, 2 * sizeof *all) && !memcmp(&cur, &all[2], sizeof cur) && !strcmp(x, "X\tcase\t1\n"));
      static char raw[20000]; FILE *f = fopen("families.txt", "r"); size_t n = fread(raw, 1, sizeof raw, f); fclose(f); assert(n > 1000 && n < sizeof raw);
      for (size_t cut = 0; cut < n; cut += 37) { f = fopen("families.txt", "w"); fwrite(raw, 1, cut, f); fclose(f); int k = memory_load(".", back_, 3, &cur, x); assert(k <= 2); for (int i = 0; i < k; i++) assert(household_ok(&back_[i])); }
      srand(4); for (int i = 0; i < 1500; i++) { static char bad[20000]; memcpy(bad, raw, n); for (int k = 0; k < 6; k++) bad[10 + (size_t)rand() % (n - 10)] = (char)(rand() % 95 + 32); f = fopen("families.txt", "w"); fwrite(bad, 1, n, f); fclose(f); int k = memory_load(".", back_, 3, &cur, x); assert(k <= 3); for (int j = 0; j < k; j++) { assert(household_ok(&back_[j])); for (int m = 0; m < back_[j].nmoments; m++) moment_text(&back_[j], &back_[j].moment[m], b, sizeof b); } }
      f = fopen("families.txt", "w"); fputs("families9\nH\n", f); fclose(f); assert(!memory_load(".", back_, 3, &cur, x) && !fopen("families.txt", "r")); f = fopen("families.txt.old", "r"); assert(f); fclose(f); remove("families.txt.old"); }
    // ---- what they say, and what's in their pockets: it fits who's at home, nothing twice, and it ends ----
    { static struct household h; char b[256]; size_t most = 0; int kinds[NPAPERS] = {0}, total = 0;
      for (uint32_t s = 1; s < 20000; s++) {
        uint32_t seed = s * 2654435761u, said = 0; struct deal d; deal_start(&d, DEAL_SEED(seed)); struct person p; person_make(&p, seed ^ 0x51ed270bu, s & 1); household_make(&h, seed, "Brenda Castillo", p.age, s & 1, d.kind, family_needs(seed, p.age), -1);
        int n = 0; for (; words_next(&h, n, &said, 0, s & 2, seed * (uint32_t)(n + 3), b, sizeof b); n++) { size_t k = strlen(b); assert(n < ENOUGH && k > 5 && k < 90 && !strchr(b, '$')); if (k > most) most = k; if (!h.girl) assert(!strstr(b, "little girl")); if (!h.boy) assert(!strstr(b, "My boy")); }
        assert(n >= 8 && n <= ENOUGH && __builtin_popcount(said) == n); total += n; said = 0; n = 0; while (words_next(&h, n, &said, 1, 0, seed, b, sizeof b)) n++; assert(n == 2);
        enum paper q[NPAPERS]; int k = wallet(&h, q); assert(k >= 3 && k <= NPAPERS && q[0] == P_LICENCE); for (int i = 0; i < k; i++) { kinds[q[i]]++; if (q[i] == P_DRAWING) assert(h.girl || h.boy); paper_text(&h, q[i], b, sizeof b); assert(strlen(b) > 20 && strlen(b) < 160 && !strchr(b, '$')); } }
      for (int i = 0; i < NPAPERS; i++) assert(kinds[i] > 500);
      printf("words: %d each before they stop, %zu at the longest\n", total / 20000, most); }
    remove("sold.txt");
    { FILE *f = fopen("ransom.txt", "w"); fputs("ransom1 1500 2 4000 9\n", f); fclose(f); }
world:
    map((u64)PED, 0x1000); map((u64)CODE, 0x1000); map((u64)HEAP, 0x40000); function(0x1edff60, f_component); function(0x1eddb30, f_amount); function(0x707c1d0, n_id); function(0x71165a0, n_way); function(0x6fb9f60, n_stars);
    { static const struct { u64 at; void *fn; } N[] = {{0x6f5d2e0, n_where}, {0x6f6b500, n_ours}, {0x71219a0, n_goto}, {0x703ee80, n_flag}, {0x7049640, n_flee}, {0x703b950, n_keep}, {0x7122410, n_still}, {0x6f641e0, n_freeze}, {0x707db30, n_aims}, {0x7177360, n_armed}, {0x7019a60, n_object}, {0x6f69dd0, n_bone}, {0x6f63bb0, n_attach}, {0x6f5b310, n_detach}, {0xc962f0, f_ref}, {0x6eecea0, n_seated}, {0x705ed00, n_wake}, {0x7064320, n_calm}, {0x711db30, n_stop}, {0x70435d0, n_bind}, {0x7119af0, n_cuff}, {0x711c520, n_cuffed}, {0x6eecbe0, n_enter}, {0x6eed140, n_seat}, {0x712d810, n_leave}, {0x719abf0, n_engine}, {0x7133b20, n_wander}, {0x6eeeb50, n_mycar}, {0x7142870, n_pose}, {0x711cbf0, n_hands}, {0x6f4f920, n_blood}, {0x6f4f8d0, n_pool}, {0x6f144d0, n_clock}, {0x6fc52e0, n_weather}, {0x7197c60, n_free}, {0x719caf0, n_sits}, {0x71ab1d0, n_seats}, {0x71278e0, n_look}, {0x712f6f0, n_looking}, {0x6ecdc70, n_speak}, {0x6ed5690, n_speaking}, {0x7036ad0, n_sweat}, {0x7035b10, n_sweats}};
      for (unsigned i = 0; i < sizeof N / sizeof *N; i++) function(N[i].at, N[i].fn); }
    function(0x7063b80, n_carries); function(0x7046ca0, n_fights); function(0x7053f30, n_carrier); function(0x6f5d230, n_exists); function(0x6f5b5b0, n_dead); function(0x6f70550, n_car); function(0x6f5b4f0, n_ped); function(0x70343c0, n_human); function(0x7033d40, n_male); function(0x6f2d010, n_out);
    map(0x7113d60, 0x2000); map(0x50000000, 0xa000); { float f[2] = {0, 1}; memcpy(PED + 0x50, f, 8); }
    comp[3] = (u64)INV; ped_ptr = (u64)PED; PED[0x30] = 3; uint32_t h = 0x60005; memcpy(PED + 0x9c, &h, 4);
    { u64 a = (u64)HEAP + 0x3000, b = (u64)HEAP + 0x5ff0, c = (u64)ITEM(0); memcpy(INV + 0x40, &a, 8); memcpy((void *)(a + 0xff8 - 0x800), &b, 8); memcpy((void *)(b + 0x18), &c, 8); }
    item(0, 6250, 0x7c407083); item(1, 48300, 0x7c407083); item(2, 0, 0x7c407083); item(3, 900, 0x7c407083); item(4, 6250, 0x1234);
    if (argc > 1) return again(argv[1]);
    desktop_start(); S = desktop_screen(); desktop_caps(PH_CAP_EXT | PH_CAP_ROWS | PH_CAP_SHOWN | PH_CAP_NATIVE); desktop_phone(1, 1, 1); settle();
    assert(row_of("Nobody") == 0 && !strcmp(val("Collect"), "$1,500") && !strcmp(val("Or straight"), "$1,500")); pick("My wallet"); assert(says("story mode"));      // from 0.1.0
    desktop_game_calls((struct desktop_game_calls){g_read, g_write, g_native}); desktop_game(3, "01.002.001"); settle(); at(-900, 300, 5); assert(row_of("Nobody") == 0 && asked);
    pick("Or straight"); assert(says("once you buy") && *qty(0) == 7750); pockets(6250);
    P[50].animal = 1; carry(50); assert(row_of("Nobody") == 0); carry(60); assert(row_of("Nobody") == 0); carries = 0; settle();
    // ---- the family: a drop point, a trace when they refuse, tricks ----
    int paid = 0, tricks = 0, refused = 0, caught = 0, cold = 0, clean = 0;
    for (int i = 2; i < 48; i++) {
        int64_t before = *qty(0); away = i & 1; P[i].girl = i % 3 == 0; float x0 = -900 + i * 40;
        at(x0, 300, 5); if (i % 4 == 3) { lost = 1; fights = i; settle(); fights = 0; }
        open_(i); away = 0; lost = 0; pick("Call the family"); assert(row_of("Ask $500") > 0);
        if (i & 2) { pick("Let the family"); wait_s(21); assert(row_of("Let the family") < 0); }
        if (i % 5 == 0) { pick("Threaten"); wait_s(21); assert(row_of("Threaten") < 0); }
        int cops = copped;
        for (int n = 0; n < 12 && row_of("Ask $500") > 0; n++) { pick(row_of("Take their") > 0 ? "Take their" : "Ask $5,000"); if (row_of("You asked") > 0) assert(row_of("Ask") < 0); wait_s(21); }
        if (row_of("Drop point") < 0) {
            assert(row_of("They hung up") > 0); refused++; home();
            if (row_of("Police trace") < 0) { cold++; settle(); }
            else if (i & 1) { at(x0 + 300, 300, 5); assert(strstr(val("Police trace"), "clear")); wait_s(62); assert(copped == cops && says("You were gone")); clean++; }
            else { assert(strstr(val("Police trace"), "further")); wait_s(62); assert(copped == cops + 1 && says("found you")); caught++; }
            assert(row_of("Police trace") < 0); desktop_event(PHONE_EV_ROW(0)); settle(); pick("Call it off"); pick("Press again"); assert(row_of("Nobody") == 0 && says("never saw")); put(i); continue; }
        assert(ways); { float d = hypotf(way_[0] - x0, way_[1] - 300); assert(d > 400 && d < 2500); }
        pick("I left them"); assert(says("isn't the drop")); to_drop(); pick("I left them"); assert(says("Take them out"));
        driver = 0; put(i); settle(); assert(says("Walk away") && !strcmp(val("Drop point"), "Now walk away")); carry(i); assert(strcmp(val("Drop point"), "Now walk away")); put(i); walk(); assert(says("wait for the money")); P[i].gone = 1; home(); wait_s(17);
        if (row_of("Or straight") < 0) { assert(says("police") && row_of("Police trace") > 0); tricks++; assert(*qty(0) == before); at(x0 + 5000, 300, 5); wait_s(62); assert(copped == cops); continue; }
        paid++; if (paid == 5) { pockets(19900); pick("Or straight"); assert(*qty(0) == 20000 && row_of("Or straight") > 0); pick("Or straight"); assert(says("can't hold") && *qty(0) == 20000); pockets(6250); before = 6250; }
        pick("Or straight"); assert(says("once you buy") && *qty(0) > before && row_of("Or straight") < 0); if (*qty(0) > 12000) pockets(6250);
    }
    printf("families, on the phone: %d paid, %d tricked, %d hung up (%d didn't care, %d got away, %d caught)\n", paid, tricks, refused, cold, clean, caught); assert(paid > 8 && tricks && cold && clean && caught && stars_ >= 2);
    // ---- the auction ----
    memset(P, 0, sizeof P); int sold = 0, scams = 0;
    for (int i = 2; i < 40; i++) {
        at(-900 + i * 30, 300, 5); open_(i); pick("Sell at auction"); assert(row_of("Eyes") > 0 && atoi(val("Age")) >= 21); pick("Put them up"); wait_s(i & 1 ? 85 : 30); assert(row_of("Sell to") == 1 && val("Highest bid")[0] == '$'); if (i & 1) assert(!strcmp(val("Closes in"), "Closed"));
        char bid[32]; snprintf(bid, sizeof bid, "%s", val("Highest bid")); pick("Sell to"); assert(row_of("Drop point") > 0 && strstr(val("Paid by"), bid));
        if (i == 5) { pick("Cancel"); pick("Press again"); assert(row_of("Drop point") < 0 && row_of("Sell at") > 0 && says("cancelled")); pick("Sell at"); pick("Put them up"); wait_s(30); pick("Sell to"); }
        if (i == 6) { P[i].dead = 1; settle(); assert(says("is dead") && row_of("Drop point") < 0 && row_of("Sell at") < 0 && !strcmp(val("Where"), "Dead, in your trunk")); pick("Call it off"); pick("Press again"); put(i); continue; }
        driver = 0; to_drop(); put(i); walk(); P[i].gone = 1; home(); wait_s(17);
        if (row_of("Or straight") < 0) { assert(says("scammed") && row_of("Police trace") < 0); scams++; } else { sold++; pockets(6250); pick("Or straight"); assert(row_of("Or straight") < 0); }
    }
    pockets(6250); printf("auctions, on the phone: %d sold, %d scams\n", sold, scams); assert(sold > 10 && scams);
    // ---- tied up, forced into the car, and fetched by the buyer ----
    memset(P, 0, sizeof P); driver = 0; fake_me.x = fake_car.x = 500; home(); next_to = 0; pick("Tie up"); wait_s(5); assert(says("right next to")); next_to = 5; P[5].animal = 1; pick("Tie up"); wait_s(5); assert(says("right next to")); next_to = 6; P[6].dead = 1; pick("Tie up"); wait_s(5); assert(says("right next to"));
    int rides = 0, coll = 0; for (int i = 7; i < 30; i++) {
        at(-900 + i * 30, 300, 5); next_to = i; pick("Tie up"); wait_s(6); assert(says("is tied up. No bag") && frozen[i] && still[i] == 1 && arrests == i - 6 && P[i].cuffed && P[i].calm && P[i].awake && !strcmp(val("Where"), "Tied up")); wait_s(95); assert(!strcmp(val("Where"), "Tied up"));      // they don't walk off
        if (i == 7) { no_car = 1; pick("Force"); wait_s(3); assert(says("Get in your car once")); inside = 1; settle(); inside = 0; settle(); stubborn = 1; }
        pick("Force"); wait_s(i == 7 ? 18 : 3); stubborn = no_car = 0; assert(says("in your car") && !frozen[i] && P[i].seated && !strcmp(val("Where"), "Tied up, in your car"));
        if (i == 8 || i == 11) { P[i].seated = 0; wait_s(3); assert(P[i].seated && !strcmp(val("Where"), "Tied up, in your car")); }      // they get out: back in
        int fam = i % 3 == 0;
        if (fam) { pick("Call the family"); for (int n = 0; n < 12 && row_of("Ask $500") > 0; n++) { pick(row_of("Take their") > 0 ? "Take their" : "Ask $2,500"); wait_s(21); } if (row_of("Drop point") < 0) { home(); at(5000, 5000, 5); wait_s(62); desktop_event(PHONE_EV_ROW(0)); settle(); pick("Call it off"); pick("Press again"); assert(!P[i].calm); P[i].gone = 1; continue; } }
        else { pick("Sell at"); pick("Put them up"); wait_s(30); pick("Sell to"); }
        assert(P[i].seat == 2); to_drop(); driver = i == 8 ? 0 : 50; fake_no_room = i == 10; swap = i == 13; int v = fake_vans, w = wanders;
        if (i == 9) { desktop_phone(1, 1, 0); }
        pick("Get them out"); if (i == 9) { wait_s(4); assert(fake_vans == v); desktop_phone(1, 1, 1); }      // they only come with the phone out
        wait_s(1); assert(!P[50].dead);
        if (i == 8 || i == 10) { assert(says("Walk away") && wanders == w && row_of("Drop point") > 0); walk(); assert(says("wait for the money")); }
        else { assert(says(fam ? "has them back" : "drives off") && fake_vans == v + 1 && wanders == w + 1 && P[i].seated && P[i].seat == 2 && P[50].seated && P[50].seat == -1 && fake_model == (fam ? 0xAFB9906D03F76A66ull : 0xF1F7FF01F23FE089ull)); rides++; }
        P[i].gone = 1; memset(&P[50], 0, sizeof P[50]); home(); wait_s(17); if (row_of("Or straight") < 0) { at(5000, 5000, 5); wait_s(62); continue; }
        // the money: in a bag at a place on the map; it's yours once you've picked it up
        pockets(6250); float sx = way_[0], sy = way_[1]; assert(row_of("Pick up your money") > 0); obj[0] = sx + 30; obj[1] = sy; bag_near = i % 2; int kn = attached, dn = detached; at(sx + 65, sy, 5); settle(); wait_s(1);
        if (bag_near) { assert(row_of("The bag with") > 0 && *qty(0) == 6250); at(sx + 31, sy, 5); } else { assert(says("exact spot")); at(sx + 1, sy, 5); }
        wait_s(6); assert(*qty(0) > 6250 && attached == kn + bag_near && P[1].pose == 0); wait_s(16); assert(detached == dn + bag_near); coll++; bag_near = 0; pockets(6250); if (row_of("Or straight") > 0) { pick("Or straight"); pockets(6250); }
    }
    printf("tied up: %d fetched, %d bags of money\n", rides, coll); assert(rides > 10 && coll > 6);
    // ---- held up with a gun: tied up and the bag, by itself; they stay where they are ----
    memset(P, 0, sizeof P); driver = 0; at(-900, 300, 5); home(); next_to = 41; pick("Hold someone"); assert(says("aim a gun")); wait_s(3); assert(row_of("Nobody") == 0); aiming = 1; armed = 0; wait_s(3); assert(row_of("Nobody") == 0); armed = 1; off_to_side = 1; wait_s(3); assert(row_of("Nobody") == 0 && !hands); off_to_side = 0;
    attached = detached = strolls = 0; desktop_phone(1, 1, 0); bag_near = 1; walked = 7; { int k = arrests; wait_s(12); assert(hands == 1 && strolls == 1 && arrests == k + 1 && P[41].calm && P[41].cuffed && attached == 1 && frozen[41] && still[41] == 1 && mine[41]); } aiming = 0; desktop_phone(1, 1, 1); settle(); desktop_event(PHONE_EV_ROW(0)); settle(); assert(!strcmp(val("Where"), "Tied up, bag on"));
    wait_s(95); assert(still[41] == 1 && !strcmp(val("Where"), "Tied up, bag on")); walked = 4; wait_s(3); assert(still[41] >= 2); walked = 0; wait_s(4);
    pick("Set the scene"); { float h0 = bag_at; pick("Bag higher"); assert(attached == 2 && bag_at > h0); pick("Turn the bag"); assert(bag_turn > 1.5f); pick("Turn the bag"); pick("Turn the bag"); pick("Turn the bag"); pick("Bag lower"); assert(bag_at == h0 && bag_turn == 0); }
    pick("Take the bag"); assert(detached == 1 && row_of("Bag over") > 0); bag_near = 0; home(); desktop_event(PHONE_EV_ROW(0)); settle(); pick("Call it off"); pick("Press again"); wait_s(2); assert(!frozen[41]); next_to = 0;
    pick("Hold someone"); wait_s(95); assert(says("Nobody was held up")); hands = 0;
    // ---- the scene ----
    pockets(6250); next_to = 40; pick("Tie up"); wait_s(6); pick("Set the scene"); pick("Do it all"); wait_s(3); assert(storm == 1 && pools == 1 && P[40].pose == 0x007211b5 && !strcmp(val("Pose"), "Begging") && !strcmp(val("Midnight"), "On"));
    pick("Pose"); assert(!strcmp(val("Pose"), "Broken") && P[40].pose == 0xa7f95286); for (int i = 0; i < 4; i++) pick("Pose"); assert(!strcmp(val("Pose"), "Hands up") && hands == 1); pick("Midnight"); assert(!storm && says("Morning")); pick("Blood"); assert(pools == 2);
    back(); pick("Sell at"); assert(!strcmp(val("Put them up"), "With a photo")); back(); pick("Call the family"); pick("Send a photo"); wait_s(21); assert(row_of("Send a photo") < 0 && row_of("Ask $500") > 0); home(); desktop_event(PHONE_EV_ROW(0)); settle(); pick("Call it off"); pick("Press again"); next_to = 0;
    pick("My hideout"); assert(strcmp(val("My hideout"), "Mark this place"));
    { FILE *f = fopen("ransom.txt", "r"); char b[200] = {0}; assert(f); size_t n = fread(b, 1, 199, f); fclose(f); assert(n && strstr(b, "shop 1 ")); }
    // ---- what became of them ----
    home(); assert(strstr(val("What became"), "28")); later += 120; wait_s(7); later += 3600; wait_s(7); assert(strstr(val("What became"), "news of")); pick("What became"); assert(S->row_count == 28); { int i = 0; for (; i < 28 && !strncmp(S->rows[i].subtitle, "Back home", 9); i++) {} assert(i < 28 && strchr(S->rows[i].subtitle, '*')); desktop_event(PHONE_EV_ROW(i)); settle(); assert(S->row_count >= 6 && S->rows[2].icon == 1 && strlen(S->rows[2].title) > 20 && row_of("Tip off") < 0); back(); assert(!strchr(S->rows[i].subtitle, '*')); } home();
    // a new one: nothing known yet; a tip brings the police to you, and changes how it ends
    memset(P, 0, sizeof P); bag_near = 0; next_to = 43; driver = 0; at(-900, 300, 5); pick("Tie up"); wait_s(6); pick("Sell at"); pick("Put them up"); wait_s(30); pick("Sell to"); to_drop(); wait_s(3); walk(); wait_s(3); P[43].gone = 1; next_to = 0; home(); wait_s(17); pick("What became"); assert(!strcmp(S->rows[0].subtitle, "Sold")); desktop_event(PHONE_EV_ROW(0)); settle(); assert(!strncmp(S->rows[2].title, "No news yet", 11));
    { int k = copped; pick("Tip off"); assert(row_of("Press again") > 0); pick("Press again"); assert(row_of("You tipped") > 0); wait_s(62); assert(copped == k + 1); } later += 3600; wait_s(7); assert(S->row_count == 8 && strstr(S->rows[5].title, "Your tip")); home(); if (row_of("Or straight") > 0) { pockets(6250); pick("Or straight"); pockets(6250); }
    // roughed up, for the photo
    next_to = 44; pick("Tie up"); wait_s(6); pick("Set the scene"); { int k = pools; pick("Rough them"); wait_s(3); assert(P[44].pose == 0x6e779613 && pools == k + 2 && !strcmp(val("Rough them"), "Done") && !strcmp(val("Pose"), "Beaten up")); } back(); pick("Call it off"); pick("Press again"); next_to = 0;
    // ---- gone, got away, and the game not saying it ----
    memset(P, 0, sizeof P); at(-900, 300, 5); carry(46); stow(46); P[46].gone = 1; settle(); settle(); assert(says("is gone") && row_of("Nobody") == 0);
    carry(47); put(47); assert(!strcmp(S->rows[0].subtitle, "Not in your trunk")); wait_s(100); assert(says("got away") && row_of("Nobody") == 0);
    lost = 1; fights = 48; settle(); fights = 0; settle(); pick("The one I hit"); assert(!strcmp(val("Where"), "In your trunk")); wait_s(100); assert(!strcmp(val("Where"), "In your trunk"));
    pick("Sell at"); pick("Put them up"); wait_s(30); pick("Sell to"); to_drop(); driver = 0; pick("I left them"); assert(says("Walk away")); walk(); assert(says("wait for")); home(); lost = 0;
    pick("What the game"); back(); pick("How it"); home();
    desktop_game(4, "01.002.001"); settle(); assert(row_of("Nobody") == 0 && row_of("Police") < 0);
    { uint8_t *p = (uint8_t *)0x6f5b5b0; p[0] = 0x90; int k = asked; settle(); settle(); assert(asked == k); p[0] = 0x55; }      // code we don't know: nothing is called
    // ---- someone, not something: they talk while you're near; the rest only once you've seen it work ----
    memset(P, 0, sizeof P); bag_near = 0; at(-900, 300, 5); home(); next_to = 45; pick("Tie up"); wait_s(6); looks = voices = sweats = 0; wait_s(90); assert(row_of("\"") > 0 && !looks && !voices && !sweats);       // nothing was tried yet
    pick("Their wallet"); assert(S->rows[0].icon == 3 && strchr(S->rows[0].title, ' ') && atoi(S->rows[0].subtitle) > 1930 && atoi(S->rows[0].subtitle) < 2010); { int n = atoi(strstr(val("The next"), "of ") + 3); assert(n >= 3); for (int i = 1; i < n; i++) { pick("The next"); assert(!strcmp(S->rows[0].title, " ") && atoi(val("The next")) == i + 1); } pick("The next"); assert(strlen(S->rows[0].title) > 5); } back(); assert(row_of("Their wallet") > 0);
    pick("Make them"); look_dead = 1; pick("They look"); wait_s(3); assert(looks == 1 && says("can't tell") && row_of("No, nothing") > 0); pick("No, nothing"); assert(!strcmp(val("They look"), "Off")); look_dead = 0; looks = 0; pick("They look"); wait_s(3); assert(looks == 1 && says("Did it?")); pick("Yes, I saw"); assert(!strcmp(val("They look"), "On"));
    voice_has = 0; pick("They make"); wait_s(3); assert(voices == 22 && says("stay silent") && !strcmp(val("They make"), "Didn't work") && row_of("Yes, I") < 0); voice_has = 2; pick("They make"); wait_s(3); assert(!strcmp(val("They make"), "Didn't work")); voice_has = 1; voices = 0; pick("They make"); wait_s(3); assert(voices == 4 && says("Did it?")); pick("Yes, I heard"); assert(!strcmp(val("They make"), "On"));
    pick("They sweat"); wait_s(3); assert(sweats == 1 && sweat_ == 100); pick("No, nothing"); { uint8_t *p = (uint8_t *)0x7036ad0; p[0] = 0x90; pick("They sweat"); wait_s(3); assert(!strcmp(val("They sweat"), "Didn't work") && sweats == 1); p[0] = 0x55; }
    back(); assert(!strcmp(val("Make them"), "2 on")); looks = 0; wait_s(40); assert(looks >= 3); wait_s(600); assert(row_of("They've stopped") > 0); next_to = 0; at(-500, 300, 5); looks = 0; wait_s(30); assert(looks <= 1);       // too far away
    pick("Call it off"); pick("Press again"); next_to = 0; assert(row_of("Nobody") == 0); next_to = 46; at(-900, 300, 5); voices = 0; pick("Tie up"); wait_s(80); assert(voices > 0 && voices < 4 && sweats == 1); home(); desktop_event(PHONE_EV_ROW(0)); settle(); pick("Call it off"); pick("Press again"); next_to = 0;
    // ---- halfway through when the app stops: the same game, another game, money that was on its way, and files from 0.7.0 ----
    memset(P, 0, sizeof P); bag_near = 0; at(-900, 300, 5); home(); next_to = 45; pick("Tie up"); wait_s(6); next_to = 0; pick("Call the family"); pick("Ask $500"); wait_s(3); copy("families.txt", "families.k"); copy("sold.txt", "sold.k");
    { char c[600]; snprintf(c, sizeof c, "%s same", argv[0]); assert(!system(c)); copy("families.k", "families.txt"); copy("sold.k", "sold.txt"); snprintf(c, sizeof c, "%s other", argv[0]); assert(!system(c));
      FILE *f = fopen("families.txt", "w"); fputs("families1\nX\tjob\t4\t77\t2\t3\t2500\t0\t1\t1\tBloodCEO\tRay Boone\n", f); fclose(f); f = fopen("ransom.txt", "w"); fputs("ransom1 0 2 4000 9\n", f); fclose(f); snprintf(c, sizeof c, "%s money", argv[0]); assert(!system(c));
      remove("families.txt"); f = fopen("sold.txt", "w"); fputs("sold1\t12345\t44\t1\t2500\t1\t4\t0\t4\t1700000000\tTheir brother\tRay Boone\nsold1\t99999\t33\t0\t2500\t0\t4\t0\t4\t1700000000\tBloodCEO\tDana Hobbs\n", f); fclose(f); snprintf(c, sizeof c, "%s old", argv[0]); assert(!system(c)); }
    remove("families.txt"); remove("families.k"); remove("sold.k"); remove("sold.txt"); remove("ransom.txt");
    puts("ok"); return 0;
}
