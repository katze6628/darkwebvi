#include <string.h>
#include "phone.h"
#include "watch.h"
// GTA VI 01.002.001 (what they are and what they take: VISE; where they are: OpenLeonidaLoader's list).
// Each takes a person or thing (two slots) and gives a yes or no, or a handle.
#define N_CARRIES  0x7063b80ull    // (ped) -> the first thing they carry
#define N_FIGHTS   0x7046ca0ull    // (ped) -> who they're hitting
#define N_CARRIER  0x7053f30ull    // (ped) -> who carries them
#define N_EXISTS   0x6f5d230ull
#define N_DEAD     0x6f5b5b0ull
#define N_IN_CAR   0x6f70550ull    // attached to any vehicle
#define N_SEATED   0x6eecea0ull    // (ped, 0, 0, 0): in a car, in a seat
#define N_MY_CAR   0x6eeeb50ull    // (ped, 0) -> the car they're in
#define N_IS_PED   0x6f5b4f0ull
#define N_HUMAN    0x70343c0ull
#define N_MALE     0x7033d40ull
#define N_OUT      0x6f2d010ull    // knocked out or worse
#define HOW (PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME)
static int g_st;                   // the first thing that went wrong
static int none(struct who w) { return !w.a && !w.b; }
static int same(struct who x, struct who y) { return x.a == y.a && x.b == y.b; }
static int known(uint64_t fn) { uint8_t b[4]; return phone_game_read(fn, b, 4) == PHONE_GAME_OK && !memcmp(b, "\x55\x48\x89\xe5", 4); }
static struct who handle(uint64_t fn, struct who w) {
    uint64_t a[2] = {w.a, w.b}, r[3] = {0};
    if (g_st || (g_st = phone_native(fn, a, 2, r, HOW))) return (struct who){0, 0};
    return (struct who){r[0], r[1]};
}
static int yes(uint64_t fn, struct who w) { uint64_t a[2] = {w.a, w.b}, r[3] = {0}; return g_st || (g_st = phone_native(fn, a, 2, r, HOW)) ? -1 : (r[0] & 0xff) != 0; }
static int person(struct who w) { return !none(w) && yes(N_EXISTS, w) == 1 && yes(N_IS_PED, w) == 1 && yes(N_HUMAN, w) == 1; }
void *watch_run(void *arg) {
    static const uint64_t MUST[] = {N_EXISTS, N_DEAD, N_IS_PED, N_HUMAN}; struct watch_job *j = arg; uint64_t id = phone_sym("PLAYER_PED_ID"), r[3] = {0};
    j->hands = j->foe = j->car = (struct who){0, 0}; j->there = j->dead = j->in_car = j->held = j->male = -1; g_st = 0;
    for (int i = 0; i < NSAW; i++) j->saw[i] = -1;
    if (!phone_game_pid() || phone_game_supported() < 0 || !phone_syms_ready()) { j->code = G_NOT_READY; return NULL; }
    if (!phone_game_supported() || !id) { j->code = G_WRONG_GAME; return NULL; }
    for (unsigned i = 0; i < sizeof MUST / sizeof *MUST; i++) if (!known(MUST[i])) { j->code = G_WRONG_GAME; return NULL; }
    if ((g_st = phone_native(id, NULL, 0, r, HOW))) goto out;
    struct who me = {r[0], r[1]}, w;
    if (none(me)) { j->code = G_NOT_READY; return NULL; }
    if (known(N_MY_CAR)) { uint64_t c[3] = {me.a, me.b, 0}, q[3] = {0}; if (!(g_st = phone_native(N_MY_CAR, c, 3, q, HOW))) j->car = (struct who){q[0], q[1]}; }
    if (!known(N_CARRIES)) j->saw[SAW_CARRY] = -2;
    else { w = handle(N_CARRIES, me); j->saw[SAW_CARRY] = !none(w); if (!same(w, me) && person(w)) { j->hands = w; j->saw[SAW_CARRY] = 2; } }
    if (!known(N_FIGHTS)) j->saw[SAW_FIGHT] = -2;
    else { w = handle(N_FIGHTS, me); j->saw[SAW_FIGHT] = !none(w); if (!same(w, me) && person(w)) { j->foe = w; j->saw[SAW_FIGHT] = 2; } }
    if (none(w = none(j->hands) || (j->mine && !none(j->victim)) ? j->victim : j->hands)) goto out;
    j->saw[SAW_THERE] = j->there = yes(N_EXISTS, w);
    if (j->there != 1) goto out;
    j->saw[SAW_DEAD] = j->dead = yes(N_DEAD, w);
    j->in_car = known(N_IN_CAR) ? yes(N_IN_CAR, w) : -2;
    if (j->in_car != 1 && !g_st && known(N_SEATED)) { uint64_t a[5] = {w.a, w.b}, q[3] = {0}; if (!(g_st = phone_native(N_SEATED, a, 5, q, HOW)) && (q[0] & 0xff)) j->in_car = 1; }
    j->saw[SAW_CAR] = j->in_car;
    j->held = same(j->hands, w); if (!j->held && known(N_CARRIER)) j->held = same(handle(N_CARRIER, w), me);
    j->saw[SAW_HELD] = j->held;
    j->saw[SAW_OUT] = known(N_OUT) ? yes(N_OUT, w) : -2;
    if (known(N_MALE)) j->male = yes(N_MALE, w);
out:
    j->code = !g_st ? G_OK : g_st == PHONE_NATIVE_OLDHOST ? G_HOST : g_st == PHONE_NATIVE_WRONG_GAME ? G_WRONG_GAME : g_st == PHONE_NATIVE_NOGAME ? G_NOT_READY : G_AWAY;
    return NULL;
}
