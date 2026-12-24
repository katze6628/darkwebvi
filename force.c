#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "phone.h"
#include "car/game.h"
#include "force.h"
#include "steps.h"
#define place place_       // (money.h has its own)
#include "people.h"
#undef place
// GTA VI 01.002.001 (what they take, and the models: VISE; where they are: OpenLeonidaLoader's list)
#define N_AIMS     0x707db30ull    // (player 0) -> free aiming
#define N_ARMED    0x7177360ull    // (ped, kinds): 4 is guns
#define N_HANDS    0x711cbf0ull    // (ped, ms, towards whom, -1, 0)
#define N_OBJECT   0x7019a60ull    // (x and y, z, metres, model, 0, 0) -> the closest one
#define N_BONE     0x6f69dd0ull    // (thing, bone) -> which
#define N_ATTACH   0x6f63bb0ull    // (thing, to, bone, x and y, z, turns (2), 0, soft, bumps, person, 2)
#define N_DETACH   0x6f5b310ull    // (thing, falls, bumps)
#define HEAD       0x34c53e77u
#define N_WHERE    0x6f5d2e0ull    // (thing, alive) -> x and y, z
#define N_EXISTS   0x6f5d230ull
#define N_DEAD     0x6f5b5b0ull
#define N_HUMAN    0x70343c0ull
#define N_MALE     0x7033d40ull
#define N_SEATED   0x6eecea0ull    // (ped, 0, 0, 0)
#define N_WAKE     0x705ed00ull    // (ped)
#define N_IGNORE   0x7064320ull    // (ped, yes)
#define N_STOP     0x711db30ull    // (ped, 0)
#define N_OURS     0x6f6b500ull    // (thing, yes, take it over): the game stops running them as a passer-by
#define N_GO_TO    0x71219a0ull    // (ped, whom, ms, metres, speed)
#define N_FLAG     0x703ee80ull    // (ped, which, yes): 215 stays in the car, 51 doesn't shift seats
#define N_FLEE     0x7049640ull    // (ped, ways, yes)
#define N_KEEP     0x703b950ull    // (ped, yes): they keep at what they were told
#define N_STILL    0x7122410ull    // (ped, ms)
#define N_FREEZE   0x6f641e0ull    // (thing, yes)
#define KNEES      0x0eac458du     // down on the knees
#define AT_WORK    0x173f7aa1u     // kneeling, both hands busy
#define N_BINDABLE 0x70435d0ull    // (ped, yes, 0)
#define N_CUFF     0x7119af0ull    // (ped)
#define N_CUFFED   0x711c520ull
#define N_ENTER    0x6eecbe0ull    // (ped, car, ms, seat, speed, 0): -2 is any seat but the driver's
#define N_SEAT     0x6eed140ull    // (ped, car, seat): at once
#define N_LEAVE    0x712d810ull    // (ped, 0, 0)
#define N_FREE     0x7197c60ull    // (car, seat) -> free: -1 drives, 0 is next to them, 1 and up are in the back
#define N_WHO_SITS 0x719caf0ull    // (car, seat) -> who
#define N_SEATS    0x71ab1d0ull    // (car) -> how many besides the driver
#define N_POSE     0x7142870ull    // (ped, pose, ms, start, 0, heading, 0)
#define RUMMAGE    0x37c8450du     // on the knees, through a bag on the ground
#define R_HAND     0xb35aba83u
#define N_ENGINE   0x719abf0ull    // (car, on, now, 0)
#define N_WANDER   0x7133b20ull    // (ped, car, speed, how, 0)
#define HOW (PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME)
#define VAN        0xF1F7FF01F23FE089ull    // Rumpo
#define SPEEDO     0xFBE64412FD712CE6ull
#define MINIVAN    0xAFB9906D03F76A66ull
static int g_st; static uint64_t g_me[2];
static int known(uint64_t fn) { uint8_t b[4]; return phone_game_read(fn, b, 4) == PHONE_GAME_OK && !memcmp(b, "\x55\x48\x89\xe5", 4); }
static const char *name_of(uint64_t fn) {
    static const struct { uint64_t fn; const char *name; } N[] = {{N_AIMS, "Aiming"}, {N_ARMED, "Armed"}, {N_HANDS, "Hands up"}, {N_OBJECT, "Find a bag"}, {N_BONE, "Their head"}, {N_ATTACH, "Bag on"}, {N_DETACH, "Bag off"}, {N_WHERE, "Where"}, {N_EXISTS, "There"}, {N_DEAD, "Dead"}, {N_HUMAN, "Human"},
        {N_MALE, "Male"}, {N_SEATED, "Seated"}, {N_WAKE, "Wake up"}, {N_IGNORE, "Stay calm"}, {N_STOP, "Stop"}, {N_KEEP, "Keep at it"}, {N_OURS, "Take over"}, {N_GO_TO, "Walk to them"}, {N_FLAG, "Stay in the car"}, {N_FLEE, "Don't run"}, {N_STILL, "Stand still"}, {N_FREEZE, "Held in place"}, {N_BINDABLE, "Can be cuffed"}, {N_CUFF, "Cuff"}, {N_CUFFED, "Cuffed"}, {N_ENTER, "Get in"}, {N_SEAT, "Put in seat"}, {N_LEAVE, "Get out"}, {N_ENGINE, "Engine"}, {N_FREE, "Free seat"}, {N_WHO_SITS, "Who sits there"}, {N_SEATS, "Seats"}, {N_POSE, "Kneel"}, {N_WANDER, "Drive off"}, {N_VEHICLE_PED_IS_IN, "Your car"}};
    for (unsigned i = 0; i < sizeof N / sizeof *N; i++) if (N[i].fn == fn) return N[i].name;
    return "?";
}
static int nat(uint64_t fn, const uint64_t *a, int n, uint64_t r[3]) {
    uint64_t none[3]; uint8_t b[4] = {0};
    if (g_st) return -1;
    if (!known(fn)) { phone_game_read(fn, b, 4); step(name_of(fn), "other code: %02x %02x %02x %02x", b[0], b[1], b[2], b[3]); return -1; }
    if ((g_st = phone_native(fn, a, n, r ? r : none, HOW))) step(name_of(fn), "the game didn't answer (%d)", g_st);
    return g_st;
}
static uint64_t bits_of(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static uint64_t two(float x, float y) { return bits_of(x) | bits_of(y) << 32; }
static int yes(uint64_t fn, const uint64_t w[2]) { uint64_t a[4] = {w[0], w[1], 0, 0}, r[3] = {0}; return !nat(fn, a, fn == N_SEATED ? 4 : 2, r) && (r[0] & 0xff); }
static int same(const uint64_t x[2], const uint64_t y[2]) { return x[0] == y[0] && x[1] == y[1]; }
static int spot(const uint64_t w[2], float p[3]) { uint64_t a[3] = {w[0], w[1], 1}, r[3] = {0}; if (nat(N_WHERE, a, 3, r)) return -1; memcpy(p, r, 12); return p[0] == 0 && p[1] == 0; }
static int usable(const uint64_t w[2]) { return !same(w, g_me) && yes(N_HUMAN, w) && !yes(N_DEAD, w) && !yes(N_SEATED, w); }
static int away(const uint64_t w[2], float *d) {        // from you, by the game's own list
    struct place_job me = {0}; float p[3]; place_read(&me);
    if (me.code != G_OK || !people_where(w, p)) return 0;
    *d = hypotf(p[0] - me.at.x, p[1] - me.at.y); return 1;
}
static void ours(const uint64_t w[2]) {                 // no passer-by any more: those go for a walk, or get out, when they've nothing to do
    uint64_t a[4] = {w[0], w[1], 1, 1}, f[4] = {w[0], w[1], 0, 0}, c[4] = {w[0], w[1], 215, 1};
    nat(N_OURS, a, 4, NULL); nat(N_FLEE, f, 4, NULL); nat(N_FLAG, c, 4, NULL); c[2] = 51; nat(N_FLAG, c, 4, NULL);
}
static void on_foot(const uint64_t w[2]) { uint64_t a[3] = {w[0], w[1], 0}; nat(N_FREEZE, a, 3, NULL); nat(N_KEEP, a, 3, NULL); nat(N_WAKE, a, 2, NULL); a[2] = 1; nat(N_IGNORE, a, 3, NULL); a[2] = 0; nat(N_STOP, a, 3, NULL); }
static void stay(struct force_job *j) {                  // without something to do the game sends them off on a walk
    uint64_t a[3] = {j->who[0], j->who[1], 1}, k[8] = {j->who[0], j->who[1], KNEES, 0xffffffff, 0}, t[3] = {j->who[0], j->who[1], 0xffffffff}; float p[3];
    ours(j->who); nat(N_IGNORE, a, 3, NULL); if (known(N_POSE)) nat(N_POSE, k, 8, NULL); else nat(N_STILL, t, 3, NULL); nat(N_KEEP, a, 3, NULL); nat(N_FREEZE, a, 3, NULL);
    if (people_where(j->who, p)) { j->x = p[0]; j->y = p[1]; }
}
static void seated(const uint64_t w[2]) { uint64_t a[3] = {w[0], w[1], 1}; ours(w); nat(N_IGNORE, a, 3, NULL); nat(N_KEEP, a, 3, NULL); }
static int sits(const uint64_t w[2], const uint64_t car[2], int seat) { uint64_t a[3] = {car[0], car[1], (uint32_t)seat}, r[3] = {0}; return !nat(N_WHO_SITS, a, 3, r) && same(r, w); }
static int back_seat(const uint64_t car[2]) {           // a free one in the back; -1: there isn't any
    static const int TRY[] = {2, 1, 3, 4, 5, 6}; uint64_t a[3] = {car[0], car[1], 0}, r[3] = {0}; int n = nat(N_SEATS, a, 2, r) ? 3 : (int32_t)r[0];
    for (unsigned i = 0; i < sizeof TRY / sizeof *TRY; i++) if (TRY[i] < n) { a[2] = (uint64_t)TRY[i]; r[0] = 0; if (!nat(N_FREE, a, 3, r) && (r[0] & 0xff)) return TRY[i]; }
    return -1;
}
static int get_in(const uint64_t w[2], const uint64_t car[2], int seat, int walk) {        // on their own feet if they can, else put there
    uint64_t a[8] = {w[0], w[1], car[0], car[1], 0xffffffff, (uint32_t)seat, bits_of(1.0f), 0}, p[5] = {w[0], w[1], car[0], car[1], (uint32_t)seat};
    if (walk) { nat(N_ENTER, a, 8, NULL); for (int i = 0; i < 30 && !g_st && !phone_job_cancelled() && !yes(N_SEATED, w); i++) usleep(400000); }
    for (int i = 0; i < 3 && !g_st && !sits(w, car, seat); i++) { nat(N_SEAT, p, 5, NULL); usleep(400000); }      // not there, or in another seat
    return yes(N_SEATED, w);
}
static int say(struct force_job *j, const char *why) { snprintf(j->why, sizeof j->why, "%s", why); return 0; }
static int scare(struct force_job *j) {                 // a gun, aimed at someone in front of you
    static struct someone p[24]; uint64_t a[3] = {0}, r[3] = {0};
    if (nat(N_AIMS, a, 1, r) || !(r[0] & 0xff)) return 0;
    a[0] = g_me[0]; a[1] = g_me[1]; a[2] = 4; if (nat(N_ARMED, a, 3, r) || !(r[0] & 0xff)) return 0;
    int n = people_near(p, 24, 15), best = -1;
    for (int i = 0; i < n; i++) if (p[i].off < 0.2f && (best < 0 || p[i].off * p[i].away < p[best].off * p[best].away)) best = i;
    if (best < 0 || !people_ref(&p[best], j->who) || !usable(j->who)) return 0;
    j->male = yes(N_MALE, j->who); on_foot(j->who); ours(j->who);
    uint64_t h[7] = {j->who[0], j->who[1], 0xffffffff, g_me[0], g_me[1], 0xffffffff, 0}; nat(N_HANDS, h, 7, NULL);
    if (!g_st) step("Hands up", "%.0f m away", p[best].away);
    return !g_st;
}
static int tie(struct force_job *j) {
    if (!j->who[0] && !j->who[1]) {
        static struct someone p[8]; int n = people_near(p, 8, 5), i = 0; step("People near you", "%d", n);
        for (; i < n; i++) if (people_ref(&p[i], j->who) && usable(j->who)) break;
        if (i >= n) { j->who[0] = j->who[1] = 0; return say(j, n < 0 ? "Can't see who's around" : "Stand right next to someone"); }
        step("Closest", "%.1f m away", p[i].away);
    }
    if (yes(N_DEAD, j->who)) return say(j, "They're dead");
    uint64_t down[8] = {j->who[0], j->who[1], KNEES, 0xffffffff, 1}, work[8] = {g_me[0], g_me[1], AT_WORK, 0xffffffff, 1}, b[4] = {j->who[0], j->who[1], 1, 0}, me[3] = {g_me[0], g_me[1], 0}; j->male = yes(N_MALE, j->who);
    if (!j->tied) { on_foot(j->who); ours(j->who); }                      // (held up: their hands stay up until you're there)
    float d = 0; int seen = away(j->who, &d); if (!seen) step("Tie them up", "can't see how far they are");
    if (seen && d > 2) {                                                  // your character walks up to them
        uint64_t g[7] = {g_me[0], g_me[1], j->who[0], j->who[1], 9000, bits_of(1.2f), bits_of(2.0f)}; nat(N_GO_TO, g, 7, NULL);
        for (int i = 0; i < 24 && !g_st && !phone_job_cancelled(); i++) { usleep(400000); if (away(j->who, &d) && d < 2) break; }
        step("Walked to them", "%.1f m away", d);
    }
    uint64_t stop[3] = {j->who[0], j->who[1], 0};
    nat(N_STOP, stop, 3, NULL); nat(N_POSE, down, 8, NULL); usleep(1300000);          // they go down on their knees,
    nat(N_STOP, me, 3, NULL); nat(N_POSE, work, 8, NULL); usleep(4200000);            // and you kneel behind them, busy with their hands
    nat(N_BINDABLE, b, 4, NULL); nat(N_CUFF, b, 2, NULL); usleep(600000); nat(N_STOP, me, 3, NULL); stay(j);
    if (!g_st) step("Cuffed", yes(N_CUFFED, j->who) ? "yes" : "the game says no");
    return !g_st;
}
static int find_bag(const float p[3], float m, uint64_t out[2]) {      // one that's lying around: a bin bag, or else a bucket. 1: found
    static const uint64_t BAGS[] = {0x08FA33BFBD24691E, 0xFA960E21966D533C, 0x8711B2B2DD0AEA02, 0xFA0ACFDF9BD9AC12, 0xAC6B13F54FA33C25, 0x30B9C7E89456909A, 0xA69F98F0C13F1D66, 0xE2966FF0FCBDB1E6, 0xF17D17287C7857FA,
        0x1BE83B68E17C94DC, 0x6EBC4E109D2CD003, 0x477989ACB58A41A3, 0xE55F3B7C9FB4AE30, 0x4ABE1EFE84FAB689, 0x2C0846808CB3D8B8, 0x24C33F7BA52ADC1C, 0xB357229F84082A91, 0x6404A07D69BEF0C5};
    for (unsigned i = 0; i < sizeof BAGS / sizeof *BAGS && !g_st; i++) {
        uint64_t a[6] = {two(p[0], p[1]), bits_of(p[2]), bits_of(m), BAGS[i], 0, 0}, r[3] = {0};
        if (!nat(N_OBJECT, a, 6, r) && (r[0] || r[1]) && yes(N_EXISTS, r)) { out[0] = r[0]; out[1] = r[1]; step("Find a bag", i < 9 ? "a bin bag, kind %u" : "a bucket, kind %u", i < 9 ? i + 1 : i - 8); return 1; }
    }
    step("Find a bag", "none within %.0f m", m); return 0;
}
static uint64_t g_bag[2], g_bagged[2], g_cash[2];
static int bag(struct force_job *j) {
    float p[3]; uint64_t r[3] = {0};
    if (!same(g_bagged, j->who) || ((g_bag[0] || g_bag[1]) && !yes(N_EXISTS, g_bag))) g_bag[0] = g_bag[1] = 0;       // (the last one went with someone else)
    g_bagged[0] = j->who[0]; g_bagged[1] = j->who[1];
    if (!g_bag[0] && !g_bag[1]) {
        if (!people_where(j->who, p) && spot(j->who, p)) return say(j, "Can't see where they are");
        if (!find_bag(p, 40, g_bag)) return say(j, "No bin bag or bucket around here");
    }
    uint64_t h[3] = {j->who[0], j->who[1], HEAD}; if (nat(N_BONE, h, 3, r) || (int32_t)r[0] < 0) { step("Their head", "not found"); return say(j, "Can't find their head"); }
    uint64_t a[14] = {g_bag[0], g_bag[1], j->who[0], j->who[1], (uint32_t)r[0], two(0.05f + 0.03f * j->high, 0), 0, two(0, 1.5707964f * j->turn), 0, 0, 0, 0, 1, 2};
    return !nat(N_ATTACH, a, 14, NULL) && !g_st;
}
static int unbag(void) { uint64_t a[4] = {g_bag[0], g_bag[1], 1, 1}; if (a[0] || a[1]) nat(N_DETACH, a, 4, NULL); g_bag[0] = g_bag[1] = 0; return 1; }
static int find_cash(struct force_job *j) {             // the bag with the money: one that lies near where it should be
    float p[3], q[3]; struct place_job me = {0}; place_read(&me); if (me.code != G_OK) return 0;
    p[0] = j->bx; p[1] = j->by; p[2] = me.at.z; g_cash[0] = g_cash[1] = 0;
    if (!find_bag(p, 60, g_cash)) return 0;
    if (spot(g_cash, q) || hypotf(q[0] - p[0], q[1] - p[1]) > 90) { step("The bag", "can't see where it is"); g_cash[0] = g_cash[1] = 0; return 0; }
    j->bx = q[0]; j->by = q[1]; return 1;
}
static int grab(void) {                                 // down on the knees, and up again with the bag in hand
    uint64_t k[8] = {g_me[0], g_me[1], RUMMAGE, 0xffffffff, 1}, me[3] = {g_me[0], g_me[1], 0}, h[3] = {g_me[0], g_me[1], R_HAND}, r[3] = {0};
    nat(N_POSE, k, 8, NULL); usleep(3500000); nat(N_STOP, me, 3, NULL);
    if ((g_cash[0] || g_cash[1]) && !nat(N_BONE, h, 3, r) && (int32_t)r[0] >= 0) { uint64_t a[14] = {g_cash[0], g_cash[1], g_me[0], g_me[1], (uint32_t)r[0], two(0.1f, 0), 0, 0, 0, 0, 0, 0, 1, 2}; nat(N_ATTACH, a, 14, NULL); }
    return !g_st;
}
static int pickup(struct force_job *j) {
    static struct spawn_job s; static struct someone p[24]; uint64_t driver[2] = {0, 0}; int n = people_near(p, 24, 70), i = 0; step("People for the van", "%d", n);
    for (; i < n && !g_st; i++) if (p[i].away > 4 && people_ref(&p[i], driver) && !same(driver, j->who) && usable(driver)) break;       // someone from the street drives for them
    if (i >= n) return say(j, "Nobody around to drive for them");
    static const uint64_t KIND[2][3] = {{VAN, SPEEDO, MINIVAN}, {MINIVAN, VAN, SPEEDO}}; uint64_t van[2] = {0, 0}; int seat = -1;
    for (int k = 0; k < 3 && seat < 0 && !g_st; k++) {      // one with room in the back
        memset(&s, 0, sizeof s); s.op = SPAWN_VEHICLE; s.model = KIND[!!j->family][k]; g_any_time = 0; spawn_run(&s);                 // on the phone's own script: on another the game clears it away again
        step("Van", "result %d", s.code);
        if (s.code != SP_OK && s.code != SP_PARTLY) return say(j, s.code == SP_NOT_SEEN || s.code == SP_REFUSED ? "No room for their van here" : s.code == SP_AWAY ? "Keep the phone out until they're here" : "Their van didn't come");
        van[0] = g_last[0]; van[1] = g_last[1]; seat = back_seat(van);
        if (seat < 0) { step("Van", "no back seat: another one"); delete_car(van); }
    }
    if (seat < 0) return say(j, "Their van has no back seat");
    uint64_t d[8] = {driver[0], driver[1], van[0], van[1], 0xffffffff}, e[5] = {van[0], van[1], 1, 1, 0};
    on_foot(driver); ours(driver); nat(N_SEAT, d, 5, NULL); usleep(500000);
    if (!sits(driver, van, -1)) { step("Driver", "didn't get in"); delete_car(van); return say(j, "Their driver ran off"); }
    seated(driver); nat(N_ENGINE, e, 5, NULL);
    on_foot(j->who); ours(j->who);
    if (!get_in(j->who, van, seat, 1)) { step("Your victim", "didn't get in"); return say(j, "They won't get in the van"); }
    seated(j->who); usleep(800000);
    for (int i = 0; i < 4 && !g_st && !(sits(driver, van, -1) && sits(j->who, van, seat)); i++) {       // both where they belong, before it leaves
        uint64_t v[5] = {j->who[0], j->who[1], van[0], van[1], (uint32_t)seat}; step("Seats", "putting them right");
        if (!sits(j->who, van, seat)) { nat(N_SEAT, v, 5, NULL); usleep(400000); }
        if (!sits(driver, van, -1)) { on_foot(driver); nat(N_SEAT, d, 5, NULL); usleep(400000); seated(driver); }
    }
    if (!sits(driver, van, -1)) return say(j, "Their driver ran off");
    d[4] = bits_of(16.0f); d[5] = 0x104083; d[6] = 0; nat(N_WANDER, d, 7, NULL);
    if (!g_st) step("Van", "drove off");
    return !g_st;
}
void *force_run(void *arg) {
    struct force_job *j = arg; uint64_t r[3] = {0}, id = phone_sym("PLAYER_PED_ID"), car[3] = {0}; g_st = 0; j->ok = 0; j->why[0] = 0;
    if (!phone_game_pid() || phone_game_supported() != 1 || !phone_syms_ready() || !id) { say(j, "Load into story mode first"); return NULL; }
    if ((g_st = phone_native(id, NULL, 0, r, HOW))) { step("You", "the game didn't answer (%d)", g_st); say(j, "Keep the phone out until it's done"); return NULL; }
    g_me[0] = r[0]; g_me[1] = r[1];
    if (!r[0] && !r[1]) { say(j, "Load into story mode first"); return NULL; }
    switch (j->op) {
    case F_SCARE: j->ok = scare(j); if (g_st) return NULL; break;
    case F_HOLD: { float p[3], x = j->x, y = j->y; if (!yes(N_DEAD, j->who) && people_where(j->who, p) && hypotf(p[0] - x, p[1] - y) > 0.7f) { step("Walked off", "%.1f m: held again", hypotf(p[0] - x, p[1] - y)); stay(j); } j->ok = 1; if (g_st) return NULL; break; }
    case F_SIT:
        if (!yes(N_DEAD, j->who) && !yes(N_SEATED, j->who) && !g_st) { on_foot(j->who); { int seat = back_seat(j->car); j->ok = get_in(j->who, j->car, seat < 0 ? 0 : seat, 0); } step("Got out", j->ok ? "put back in" : "can't put them back"); if (j->ok) seated(j->who); } else j->ok = 1;
        if (g_st) return NULL;
        break;
    case F_TIE: j->ok = tie(j); break;
    case F_BAG: j->ok = bag(j); break;
    case F_UNBAG: j->ok = unbag(); break;
    case F_PUSH: {
        uint64_t a[3] = {g_me[0], g_me[1], 0}; float d = 0;
        for (int last = 0; last < 2 && !car[0] && !car[1]; last++) { a[2] = (uint64_t)last; nat(N_VEHICLE_PED_IS_IN, a, 3, car); }       // the one you're in, or were in last
        if (!car[0] && !car[1]) { car[0] = j->car[0]; car[1] = j->car[1]; if (car[0] || car[1]) step("Your car", "the last one you drove"); }
        if (!car[0] && !car[1]) { step("Your car", "you have none"); say(j, "Get in your car once, so I know which"); break; }
        if (away(j->who, &d) && d > 30) { step("Force them in", "%.0f m away", d); say(j, "You're too far from them"); break; }
        on_foot(j->who); ours(j->who); { int seat = back_seat(car); step("Back seat", seat < 0 ? "this car has none free" : "number %d", seat); j->ok = get_in(j->who, car, seat < 0 ? 0 : seat, 1); }
        if (j->ok) { seated(j->who); j->car[0] = car[0]; j->car[1] = car[1]; } else say(j, "There's no seat for them, or it's too far");
        break;
    }
    case F_OUT: { uint64_t a[4] = {j->who[0], j->who[1], 0, 0}; nat(N_KEEP, a, 3, NULL); nat(N_LEAVE, a, 4, NULL); for (int i = 0; i < 15 && yes(N_SEATED, j->who); i++) usleep(400000); j->ok = !yes(N_SEATED, j->who); if (j->ok) { usleep(1200000); stay(j); } if (!j->ok) say(j, "They won't get out"); break; }
    case F_FIND: j->ok = find_cash(j); break;
    case F_GRAB: j->ok = grab(); break;
    case F_DROP: { uint64_t a[4] = {g_cash[0], g_cash[1], 1, 1}; if (a[0] || a[1]) nat(N_DETACH, a, 4, NULL); g_cash[0] = g_cash[1] = 0; j->ok = 1; break; }
    case F_PICKUP:
        if (setup() != SP_OK) { step("Car code", "isn't in (%d)", setup()); say(j, "Their van can't come"); break; }
        j->ok = pickup(j); break;
    }
    if (g_st) { j->ok = 0; say(j, "Keep the phone out until it's done"); }
    return NULL;
}
