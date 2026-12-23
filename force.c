#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "phone.h"
#include "car/game.h"
#include "force.h"
// GTA VI 01.002.001 (what they take: VISE; where they are: OpenLeonidaLoader's list)
#define N_CLOSEST  0x70385b0ull    // (x and y, z, metres, 1, 1, ped *, 0, 0, -1, 0) -> is there one
#define N_WHERE    0x6f5d2e0ull    // (thing, alive) -> x and y, z
#define N_EXISTS   0x6f5d230ull
#define N_DEAD     0x6f5b5b0ull
#define N_HUMAN    0x70343c0ull
#define N_MALE     0x7033d40ull
#define N_SEATED   0x6eecea0ull    // (ped, 0, 0, 0)
#define N_WAKE     0x705ed00ull    // (ped)
#define N_IGNORE   0x7064320ull    // (ped, yes)
#define N_STOP     0x711db30ull    // (ped, 0)
#define N_ARREST   0x711de10ull    // (who, whom)
#define N_BINDABLE 0x70435d0ull    // (ped, yes, 0)
#define N_CUFF     0x7119af0ull    // (ped)
#define N_CUFFED   0x711c520ull
#define N_ENTER    0x6eecbe0ull    // (ped, car, ms, seat, speed, 0): -2 is any seat but the driver's
#define N_SEAT     0x6eed140ull    // (ped, car, seat): at once
#define N_LEAVE    0x712d810ull    // (ped, 0, 0)
#define N_ENGINE   0x719abf0ull    // (car, on, now, 0)
#define N_WANDER   0x7133b20ull    // (ped, car, speed, how, 0)
#define HOW (PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME)
#define VAN        0xF1F7FF01F23FE089ull    // Rumpo
#define MINIVAN    0xAFB9906D03F76A66ull
static int g_st; static uint64_t g_me[2];
static int known(uint64_t fn) { uint8_t b[4]; return phone_game_read(fn, b, 4) == PHONE_GAME_OK && !memcmp(b, "\x55\x48\x89\xe5", 4); }
static int nat(uint64_t fn, const uint64_t *a, int n, uint64_t r[3]) {
    uint64_t none[3];
    if (g_st || !known(fn)) { if (!g_st) phone_log("force: no %#llx", (unsigned long long)fn); return -1; }
    if ((g_st = phone_native(fn, a, n, r ? r : none, HOW))) phone_log("force: %#llx gave %d", (unsigned long long)fn, g_st);
    return g_st;
}
static uint64_t bits_of(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static uint64_t two(float x, float y) { return bits_of(x) | bits_of(y) << 32; }
static int yes(uint64_t fn, const uint64_t w[2]) { uint64_t a[4] = {w[0], w[1], 0, 0}, r[3] = {0}; return !nat(fn, a, fn == N_SEATED ? 4 : 2, r) && (r[0] & 0xff); }
static int same(const uint64_t x[2], const uint64_t y[2]) { return x[0] == y[0] && x[1] == y[1]; }
static int spot(const uint64_t w[2], float p[3]) { uint64_t a[3] = {w[0], w[1], 1}, r[3] = {0}; if (nat(N_WHERE, a, 3, r)) return -1; memcpy(p, r, 12); return p[0] == 0 && p[1] == 0; }
static int closest(const float p[3], float m, uint64_t who[2]) {
    static uint64_t out; static int pid; uint64_t z[2] = {0, 0}, r[3] = {0};
    if (pid != phone_game_pid() || !out) { pid = phone_game_pid(); out = phone_data_alloc("ransom.who", 64); }
    if (!out || phone_game_write(out, z, 16) != PHONE_GAME_OK) return -1;
    uint64_t a[10] = {two(p[0], p[1]), bits_of(p[2]), bits_of(m), 1, 1, out, 0, 0, 0xffffffff, 0};
    if (nat(N_CLOSEST, a, 10, r) || !(r[0] & 0xff) || phone_game_read(out, who, 16) != PHONE_GAME_OK) return -1;
    return !who[0] && !who[1];
}
static void on_foot(const uint64_t w[2]) { uint64_t a[3] = {w[0], w[1], 0}; nat(N_WAKE, a, 2, NULL); a[2] = 1; nat(N_IGNORE, a, 3, NULL); a[2] = 0; nat(N_STOP, a, 3, NULL); }
static int get_in(const uint64_t w[2], const uint64_t car[2], int walk) {        // on their own feet if they can, else put there
    uint64_t a[8] = {w[0], w[1], car[0], car[1], 0xffffffff, 0xfffffffe, bits_of(1.0f), 0};
    if (walk) { nat(N_ENTER, a, 8, NULL); for (int i = 0; i < 35 && !g_st && !phone_job_cancelled(); i++, usleep(400000)) if (yes(N_SEATED, w)) return 1; }
    for (int seat = 2; seat >= 0 && !g_st; seat--) { a[4] = (uint64_t)seat; nat(N_SEAT, a, 5, NULL); usleep(400000); if (yes(N_SEATED, w)) return 1; }
    return 0;
}
static int say(struct force_job *j, const char *why) { snprintf(j->why, sizeof j->why, "%s", why); return 0; }
static int tie(struct force_job *j) {
    float p[3];
    if (!j->who[0] && !j->who[1]) {
        if (spot(g_me, p) || closest(p, 4, j->who) || same(j->who, g_me)) { j->who[0] = j->who[1] = 0; return say(j, "Stand right next to someone"); }
    }
    if (!yes(N_EXISTS, j->who) || !yes(N_HUMAN, j->who)) return say(j, "That's not a person");
    if (yes(N_DEAD, j->who)) return say(j, "They're dead");
    if (yes(N_SEATED, j->who)) return say(j, "They're in a car");
    uint64_t a[4] = {g_me[0], g_me[1], j->who[0], j->who[1]}, b[4] = {j->who[0], j->who[1], 1, 0}; j->male = yes(N_MALE, j->who);
    on_foot(j->who); nat(N_ARREST, a, 4, NULL); usleep(3500000);          // you, the way an officer does it
    nat(N_BINDABLE, b, 4, NULL); nat(N_CUFF, b, 2, NULL); usleep(600000);
    uint64_t me[3] = {g_me[0], g_me[1], 0}; nat(N_STOP, me, 3, NULL);
    if (known(N_CUFFED)) phone_log("force: cuffed %d", yes(N_CUFFED, j->who));
    return !g_st;
}
static int pickup(struct force_job *j) {
    static struct spawn_job s; float p[3]; uint64_t driver[2] = {0, 0}, w[2]; int found = 0;
    if (spot(g_me, p)) return say(j, "Nobody came");
    for (int ring = 0; ring < 3 && !found && !g_st; ring++) for (int i = 0; i < 8 && !found && !g_st; i++) {       // someone from the street drives for them
        float d = 12.0f + 14.0f * ring, q[3] = {p[0] + d * cosf(i * 0.7853982f), p[1] + d * sinf(i * 0.7853982f), p[2]};
        found = !closest(q, 9.0f + 4.0f * ring, w) && !same(w, g_me) && !same(w, j->who) && yes(N_HUMAN, w) && !yes(N_DEAD, w) && !yes(N_SEATED, w);
        if (found) { driver[0] = w[0]; driver[1] = w[1]; }
    }
    if (!found) return say(j, "Nobody around to drive for them");
    memset(&s, 0, sizeof s); s.op = SPAWN_VEHICLE; s.model = j->family ? MINIVAN : VAN; g_any_time = 1; spawn_run(&s); g_any_time = 0;
    if (s.code != SP_OK && s.code != SP_PARTLY) return say(j, s.code == SP_NOT_SEEN || s.code == SP_REFUSED ? "No room for their van here" : "Their van didn't come");
    uint64_t van[2] = {g_last[0], g_last[1]}, d[8] = {driver[0], driver[1], van[0], van[1], 0xffffffff}, e[5] = {van[0], van[1], 1, 1, 0};
    on_foot(driver); nat(N_SEAT, d, 5, NULL); usleep(500000);
    if (!yes(N_SEATED, driver)) { delete_car(van); return say(j, "Their driver ran off"); }
    nat(N_ENGINE, e, 5, NULL);
    if (!j->tied) on_foot(j->who);
    if (!get_in(j->who, van, 1)) return say(j, "They won't get in the van");
    usleep(1500000);
    d[4] = bits_of(16.0f); d[5] = 0x104083; d[6] = 0; nat(N_WANDER, d, 7, NULL);
    return !g_st;
}
void *force_run(void *arg) {
    struct force_job *j = arg; uint64_t r[3] = {0}, id = phone_sym("PLAYER_PED_ID"), car[3] = {0}; struct place c, me; g_st = 0; j->ok = 0; j->why[0] = 0;
    if (setup() != SP_OK || !id) { say(j, "Load into story mode first"); return NULL; }
    if ((g_st = phone_native(id, NULL, 0, r, HOW))) { say(j, "Keep the phone out until it's done"); return NULL; }
    g_me[0] = r[0]; g_me[1] = r[1];
    if (!r[0] && !r[1]) { say(j, "Load into story mode first"); return NULL; }
    switch (j->op) {
    case F_TIE: j->ok = tie(j); break;
    case F_PUSH: {
        uint64_t a[3] = {g_me[0], g_me[1], 1};
        nat(N_VEHICLE_PED_IS_IN, a, 3, car);
        if ((!car[0] && !car[1]) || car_where(car, &c) || player_place(&me) || hypotf(c.x - me.x, c.y - me.y) > 25) { say(j, "Your car has to be close"); break; }
        if (!j->tied) on_foot(j->who);
        j->ok = get_in(j->who, car, 1); if (!j->ok) say(j, "There's no seat for them"); break;
    }
    case F_OUT: { uint64_t a[4] = {j->who[0], j->who[1], 0, 0}; nat(N_LEAVE, a, 4, NULL); for (int i = 0; i < 15 && yes(N_SEATED, j->who); i++) usleep(400000); j->ok = !yes(N_SEATED, j->who); if (!j->ok) say(j, "They won't get out"); break; }
    case F_PICKUP: j->ok = pickup(j); break;
    }
    if (g_st) { j->ok = 0; say(j, "Keep the phone out until it's done"); }
    return NULL;
}
