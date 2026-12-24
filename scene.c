#include <string.h>
#include "phone.h"
#include "scene.h"
#include "steps.h"
// GTA VI 01.002.001 (what they take, and the poses: VISE; where they are: OpenLeonidaLoader's list)
#define N_WAKE    0x705ed00ull     // (ped): not knocked out any more
#define N_IGNORE  0x7064320ull     // (ped, yes): they don't react to anything
#define N_KEEP    0x703b950ull     // (ped, yes)
#define N_FREEZE  0x6f641e0ull     // (thing, yes)
#define N_STOP    0x711db30ull     // (ped, 0): whatever they were doing
#define N_POSE    0x7142870ull     // (ped, pose, ms, start, 0, heading, 0)
#define N_HANDS   0x711cbf0ull     // (ped, ms, towards whom, -1, 0)
#define N_WHERE   0x6f5d2e0ull     // (thing, alive) -> x and y, z
#define N_BLOOD   0x6f4f920ull     // (ped): blood under them
#define N_POOL    0x6f4f8d0ull     // (x and y, z, 0): blood on the ground
#define N_CLOCK   0x6f144d0ull     // (hour, minute, second, 0)
#define N_WEATHER 0x6fc52e0ull     // (weather, now, keep, 0, seconds, 0, 0)
#define THUNDER   0xb677829fu
#define CLEAR     0x36a83d84u
#define HOW (PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME)
const char *const POSES[NPOSES] = {"Hands up", "Begging", "Broken", "Terrified", "On the floor", "Passed out", "Beaten up"};
static const uint32_t POSE[NPOSES] = {0, 0x007211b5, 0xa7f95286, 0x75fe6929, 0x6f797360, 0x25aba0af, 0x6e779613};
static int g_st;
static int known(uint64_t fn) { uint8_t b[4]; return phone_game_read(fn, b, 4) == PHONE_GAME_OK && !memcmp(b, "\x55\x48\x89\xe5", 4); }
static void call(uint64_t fn, const uint64_t *a, int n, uint64_t r[3]) { uint64_t none[3]; if (!g_st && (g_st = phone_native(fn, a, n, r ? r : none, HOW))) step("Scene", "%#llx didn't answer (%d)", (unsigned long long)fn, g_st); }
static void maybe(uint64_t fn, const uint64_t *a, int n) { if (known(fn)) call(fn, a, n, NULL); else step("Scene", "%#llx is other code", (unsigned long long)fn); }      // nice to have
void *scene_run(void *arg) {
    static const uint64_t MUST[] = {N_POSE, N_STOP, N_POOL, N_WEATHER, N_STOP}; struct scene_job *j = arg; uint64_t a[8] = {j->who.a, j->who.b}, r[3] = {0}, me[3] = {0}, id = phone_sym("PLAYER_PED_ID"); g_st = 0;
    if (!phone_game_pid() || phone_game_supported() < 0 || !phone_syms_ready()) { j->code = G_NOT_READY; return NULL; }
    if (!phone_game_supported() || !id || !known(MUST[j->op])) { j->code = G_WRONG_GAME; return NULL; }
    switch (j->op) {
    case SC_POSE:
        maybe(N_WAKE, a, 2); a[2] = 1; maybe(N_IGNORE, a, 3); a[2] = 0; call(N_STOP, a, 3, NULL);
        if (j->pose == 0 && known(N_HANDS)) { call(id, NULL, 0, me); a[2] = 0xffffffff; a[3] = me[0]; a[4] = me[1]; a[5] = 0xffffffff; a[6] = 0; call(N_HANDS, a, 7, NULL); }
        else { a[2] = POSE[j->pose ? j->pose % NPOSES : 1]; a[3] = 0xffffffff; a[4] = 1; call(N_POSE, a, 8, NULL); }
        break;
    case SC_FREE: a[2] = 0; maybe(N_FREEZE, a, 3); maybe(N_KEEP, a, 3); maybe(N_IGNORE, a, 3); call(N_STOP, a, 3, NULL); break;
    case SC_BLOOD:
        if (known(N_BLOOD)) call(N_BLOOD, a, 2, NULL);
        a[2] = 1; if (!known(N_WHERE)) break;
        call(N_WHERE, a, 3, r); if (!g_st && r[0]) { uint64_t p[3] = {r[0], r[1], 0}; call(N_POOL, p, 3, NULL); }
        break;
    case SC_STORM: { uint64_t c[4] = {0, 0, 0, 0}, w[7] = {THUNDER, 1, 1, 0, 0, 0, 0}; maybe(N_CLOCK, c, 4); call(N_WEATHER, w, 7, NULL); break; }
    case SC_CALM: { uint64_t c[4] = {8, 0, 0, 0}, w[7] = {CLEAR, 1, 0, 0, 0, 0, 0}; maybe(N_CLOCK, c, 4); call(N_WEATHER, w, 7, NULL); break; }
    }
    j->code = !g_st ? G_OK : g_st == PHONE_NATIVE_OLDHOST ? G_HOST : g_st == PHONE_NATIVE_WRONG_GAME ? G_WRONG_GAME : g_st == PHONE_NATIVE_NOGAME ? G_NOT_READY : G_AWAY;
    return NULL;
}
