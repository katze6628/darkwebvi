#include <string.h>
#include <unistd.h>
#include "life.h"
#include "phone.h"
#include "steps.h"
// GTA VI 01.002.001 (what they take: VISE; where they are: OpenLeonidaLoader's list)
#define N_LOOK      0x71278e0ull     // (ped, at whom, ms, ?, ?, -)
#define N_LOOKING   0x712f6f0ull     // (ped) -> how it's going
#define N_SPEAK     0x6ecdc70ull     // (ped, request *) -> yes
#define N_SPEAKING  0x6ed5690ull     // (ped) -> what they're saying now, 0 nothing. Heard and read back in the game (VISE, ambient-speech)
#define N_SWEAT     0x7036ad0ull     // (ped, how much)
#define N_GET_SWEAT 0x7035b10ull     // (ped) -> how much
#define HOW (PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME)
static int g_st;
static int known(uint64_t fn) { uint8_t b[4]; return phone_game_read(fn, b, 4) == PHONE_GAME_OK && !memcmp(b, "\x55\x48\x89\xe5", 4); }
static int call(uint64_t fn, const uint64_t *a, int n, uint64_t r[3]) { memset(r, 0, 24); if (!g_st) g_st = phone_native(fn, a, n, r, HOW); return g_st; }
static uint32_t name(const char *s) { uint32_t x = 0; for (; *s; s++) { x += (uint8_t)*s; x += x << 10; x ^= x >> 6; } return x; }       // how the game names a kind of line
// the last two aren't what someone in this spot would say: they only show whether a voice works at all
static const char *const LINES[] = {"generic_frightened_high", "generic_frightened_med", "generic_shocked_high", "generic_shocked_med", "frightened", "shocked", "generic_frightened", "generic_shocked", "scared", "generic_scared", "plead", "generic_plead", "beg", "panic", "scream", "whimper", "cower", "generic_whimper", "generic_curse_high", "curse", "greet_friendly", "generic_greet"};
enum { NLINES = sizeof LINES / sizeof *LINES, NFIT = NLINES - 2 };
static int speak(struct life_job *j, int way) {
    uint64_t cave, r[3], a[12] = {N_SPEAK, j->who.a, j->who.b, 0, 0, name(LINES[way]), 0xa7d938a5ffffffffull, 0x400000000ull, 2, 0, 0, 0x0001010100000002ull}, w[2] = {j->who.a, j->who.b};
    if (cave_at(&cave) != G_OK || call(cave, a, 12, r) || r[1] != 1) return 0;
    for (int i = 0; i < 5 && !g_st; i++) { usleep(120000); if (!call(N_SPEAKING, w, 2, r) && (uint32_t)r[0] == name(LINES[way])) return 1; }
    return 0;
}
static int look(struct life_job *j, int way) {
    uint64_t id = phone_sym("PLAYER_PED_ID"), me[3], r[3], w[2] = {j->who.a, j->who.b}, was; if (!id || call(id, NULL, 0, me)) return 0;
    int sure = known(N_LOOKING); if (sure) call(N_LOOKING, w, 2, r); was = r[0] & 0xffffffff; if (!sure) was = 0;
    uint64_t a[8] = {j->who.a, j->who.b, me[0], me[1], 12000, way & 1, way & 2 ? 3 : 2, 0};
    if (call(N_LOOK, a, 8, r)) return 0;
    if (!j->trying || !sure) return j->trying ? -1 : 1;
    for (int i = 0; i < 4 && !g_st; i++) { usleep(150000); if (!call(N_LOOKING, w, 2, r) && (r[0] & 0xffffffff) != was) { step("Look at you", "%d, was %d", (int)r[0], (int)was); return 1; } }
    step("Look at you", "still %d", (int)was); return -1;
}
static int sweat(struct life_job *j) {
    float v = 100, got; uint32_t b; memcpy(&b, &v, 4); uint64_t a[3] = {j->who.a, j->who.b, b}, r[3];
    if (call(N_SWEAT, a, 3, r)) return 0;
    if (!known(N_GET_SWEAT)) return -1;
    if (call(N_GET_SWEAT, a, 2, r)) return 0;
    b = (uint32_t)r[0]; memcpy(&got, &b, 4); step("Sweat", "%.1f", got); return got > 0;
}
void *life_run(void *arg) {
    static const uint64_t NEEDS[NLIVES] = {N_LOOK, N_SPEAK, N_SWEAT}; struct life_job *j = arg; j->ok = 0; g_st = 0;
    if (!phone_game_pid() || phone_game_supported() != 1 || !phone_syms_ready()) return NULL;
    if (!known(NEEDS[j->op]) || (j->op == L_VOICE && !known(N_SPEAKING))) { step("Alive", "%d: other code", (int)j->op); return NULL; }
    if (j->op == L_LOOK) j->ok = look(j, j->way);
    else if (j->op == L_SWEAT) j->ok = sweat(j);
    else if (!j->trying) j->ok = j->way >= 0 && j->way < NFIT && speak(j, j->way);
    else {
        for (int i = 0; i < NLINES && !g_st && !phone_job_cancelled(); i++) if (speak(j, i)) { step("Voice", "says %s", LINES[i]); j->ok = i < NFIT; j->way = i; break; }
        if (!j->ok) step("Voice", "nothing that fits");
    }
    if (g_st) { step("Alive", "the game didn't answer (%d)", g_st); j->ok = 0; }
    return NULL;
}
