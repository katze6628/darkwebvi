// Spawning a vehicle in GTA VI 01.002.001.
//   1. REQUEST_MODEL (the 64-bit model hash).
//   2. The game's vehicle creation request, at a spot ahead of the player, again and again while it answers "model
//      still loading" (status 1). Status 5: accepted, and the vehicle appears a few frames later.
//   3. Find it: a pool slot that was free before, holding our model, near that spot.
//   4. Take a script reference to it (to get in, or delete it later) and let the model go.
// Memory is only read. Every change goes through the game's own functions, on its script thread (phone_native).
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "phone.h"
#include "proto.h"
#include "game.h"
#include "vehicles.h"
#include "cave/cave.h"

// natives (handlers)
#define N_REQUEST_MODEL     0x70d1e10ull   // (model, 0)
#define N_RELEASE_MODEL     0x70d6590ull   // (model, 0)
#define N_PUT_IN_SEAT       0x6eed140ull   // (ped, vehicle, seat)
// ordinary functions, called through the cave
#define F_CREATE            0x71dd370ull   // (request *, result *, int *status) -> int
#define F_MAKE_REF          0xc962f0ull    // (entity, ref *, 2)
#define F_DELETE            0x2cca6b0ull   // (entity)
// data
#define D_VEHICLE_POOL      0xdc27180ull   // -> {objects, u32 stride, u32 count, .., +0x20: u32 state per slot}

#define IN_USE      0x1ffffu    // a slot's state bits while it holds a vehicle
#define MAX_SLOTS   4096
#define LOAD_S      20          // for the model to stream in
#define APPEAR_S    10          // for the vehicle to turn up after the game said yes
#define NEAR_M      40.0f

int g_pid;                      // the game the rest of these belong to
uint64_t g_cave, g_player_ptr, g_player_id;
uint64_t g_last[2];             // the last vehicle delivered
int g_any_time;
static uint32_t g_before[MAX_SLOTS], g_now[MAX_SLOTS];

static uint64_t bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
int stopped(void) { return phone_job_cancelled() || phone_game_pid() != g_pid; }

// One call on the phone's own script (it stays loaded, so the vehicle isn't cleaned up with some short-lived script).
int call(const char *what, uint64_t fn, const uint64_t *args, int argc, uint64_t ret[3]) {
    ret[0] = ret[1] = ret[2] = 0;
    int st = phone_native(fn, args, argc, ret, PHONE_NATIVE_WAIT(5) | (g_any_time ? PHONE_NATIVE_ANY_TIME : 0));
    if (st) phone_log("%s: call failed (%d)", what, st);
    return st;
}
enum spawn_code call_error(int st) {
    return st == PHONE_NATIVE_TIMEOUT || st == PHONE_NATIVE_BUSY ? SP_AWAY : st == PHONE_NATIVE_OLDHOST ? SP_HOST
         : st == PHONE_NATIVE_WRONG_GAME ? SP_WRONG_GAME : SP_NOT_READY;
}

// The code we're about to call is there: natives begin like every native, the rest at least like a function.
int code_is_there(const struct code *c, int n) {
    static const uint8_t start[4] = {0x55, 0x48, 0x89, 0xe5};    // push rbp; mov rbp, rsp
    for (int i = 0; i < n; i++) {
        uint8_t b[16]; char hex[33];
        if (rd(c[i].at, b, sizeof b)) { phone_log("%s: can't read %#llx", c[i].name, (unsigned long long)c[i].at); return 0; }
        for (int k = 0; k < 16; k++) { hex[2 * k] = "0123456789abcdef"[b[k] >> 4]; hex[2 * k + 1] = "0123456789abcdef"[b[k] & 15]; }
        hex[32] = 0;
        phone_log("%-18s %#llx  %s", c[i].name, (unsigned long long)c[i].at, hex);    // (ready for FruitBasket's address table)
        if (c[i].native ? memcmp(b, start, 4) != 0 : b[0] == 0xcc || b[0] == 0) { phone_log("%s doesn't start like a function", c[i].name); return 0; }
    }
    return 1;
}

// Once per run of the game: check the code we're about to call, and have phoned put the cave in.
enum spawn_code setup(void) {
    int pid = phone_game_pid();
    if (!pid) return SP_NOT_READY;
    if (pid != g_pid) { g_pid = pid; g_cave = 0; g_last[0] = g_last[1] = 0; }
    if (g_cave) return SP_OK;
    if (phone_game_supported() == 0) return SP_WRONG_GAME;
    if (phone_game_supported() != 1 || !phone_syms_ready()) return SP_NOT_READY;
    g_player_ptr = phone_sym("PLAYER_PED_PTR"); g_player_id = phone_sym("PLAYER_PED_ID");
    if (!g_player_ptr || !g_player_id) return SP_WRONG_GAME;

    static const struct code code[] = {
        {"REQUEST_MODEL", N_REQUEST_MODEL, 1}, {"RELEASE_MODEL", N_RELEASE_MODEL, 1},
        {"VEHICLE_PED_IS_IN", N_VEHICLE_PED_IS_IN, 1}, {"PUT_IN_SEAT", N_PUT_IN_SEAT, 1},
        {"CREATE", F_CREATE, 0}, {"MAKE_REF", F_MAKE_REF, 0}, {"ENTITY_OF_REF", F_ENTITY_OF_REF, 0}, {"DELETE", F_DELETE, 0},
    };
    if (!code_is_there(code, sizeof code / sizeof *code)) return SP_WRONG_GAME;

    uint32_t h = 2166136261u; char tag[32];    // a tag per version of the cave: an update gets a block of its own
    for (unsigned i = 0; i < sizeof CAVE; i++) h = (h ^ CAVE[i]) * 16777619u;
    snprintf(tag, sizeof tag, "ransomcar.%08x", h);
    uint64_t at = phone_code_alloc(tag, sizeof CAVE, 0);
    int st = at ? phone_code_write(tag, 0, CAVE, sizeof CAVE, NULL) : phone_code_status();
    if (!at || st != PH_CODE_OK) { phone_log("no code space (%d)", st); return st == PH_CODE_NOGAME ? SP_NOT_READY : SP_HOST; }
    phone_log("ready, cave at %#llx", (unsigned long long)at);
    g_cave = at;
    return SP_OK;
}

void place_of(const uint8_t *e, struct place *p) {     // an entity's first 0xa0 bytes
    int16_t sector[2];
    memcpy(&p->fx, e + 0x50, 4); memcpy(&p->fy, e + 0x54, 4);
    memcpy(&p->x, e + 0x70, 4); memcpy(&p->y, e + 0x74, 4); memcpy(&p->z, e + 0x78, 4);
    memcpy(sector, e + 0x7c, 4);
    p->x += 32.0f * sector[0]; p->y += 32.0f * sector[1];
}
int player_place(struct place *p) {
    uint64_t ent; uint8_t e[0xa0];
    if (rd(g_player_ptr, &ent, 8) || !ent || rd(ent, e, sizeof e) || e[0x30] != 3) return -1;
    place_of(e, p);
    float len = p->fx * p->fx + p->fy * p->fy;
    if (!(fabsf(p->x) < 32768 && fabsf(p->y) < 32768 && fabsf(p->z) < 32768) || !(len < 1.5f)) return -1;
    if (len < 0.01f) { p->fx = 0; p->fy = 1; } else { len = sqrtf(len); p->fx /= len; p->fy /= len; }
    return 0;
}

struct pool { uint64_t objects, state; uint32_t stride, count; };
static int read_pool(struct pool *p, uint32_t *state) {
    uint64_t at, h[5];
    if (rd(D_VEHICLE_POOL, &at, 8) || !at || rd(at, h, sizeof h)) return -1;
    p->objects = h[0]; p->stride = (uint32_t)h[1]; p->count = (uint32_t)(h[1] >> 32); p->state = h[4];
    if (!p->objects || !p->state || p->stride < 0xa0 || p->stride > 0x10000 || !p->count || p->count > MAX_SLOTS) return -1;
    return rd(p->state, state, p->count * 4) ? -1 : 0;
}
// The new vehicle: 1 found, 0 not there (yet), -1 the pool can't be read.
static int find_new(uint64_t model, const struct place *at, uint64_t *entity, uint32_t *handle) {
    struct pool p;
    if (read_pool(&p, g_now)) return -1;
    for (uint32_t i = 0; i < p.count; i++) {
        if ((g_now[i] & IN_USE) != IN_USE || (g_before[i] & IN_USE) == IN_USE) continue;
        uint8_t e[0xa0]; uint64_t info, m; struct place v;
        if (rd(p.objects + (uint64_t)i * p.stride, e, sizeof e) || e[0x30] != 2) continue;
        memcpy(&info, e + 0x20, 8);
        if (!info || rd(info + 0x60, &m, 8) || m != model) continue;
        place_of(e, &v);
        if (!(hypotf(v.x - at->x, v.y - at->y) < NEAR_M)) continue;    // the same model, but traffic
        *entity = p.objects + (uint64_t)i * p.stride; memcpy(handle, e + 0x9c, 4);
        return 1;
    }
    return 0;
}

int delete_car(const uint64_t ref[2]) {
    uint64_t ped[3], r[3];
    if (call("PLAYER_PED_ID", g_player_id, NULL, 0, ped) || (!ped[0] && !ped[1])) return -1;
    uint64_t a[8] = {3, F_ENTITY_OF_REF, F_DELETE, N_VEHICLE_PED_IS_IN, ped[0], ped[1], ref[0], ref[1]};
    return call("delete", g_cave, a, 8, r) ? -1 : r[0] == 1 ? 1 : r[0] == 2 ? 2 : 0;
}
static enum spawn_code delete_last(void) {
    if (!g_last[0] && !g_last[1]) return SP_NONE;
    uint64_t ped[3], r[3];
    int st = call("PLAYER_PED_ID", g_player_id, NULL, 0, ped);
    if (st) return call_error(st);
    if (!ped[0] && !ped[1]) return SP_NOT_READY;
    uint64_t a[8] = {3, F_ENTITY_OF_REF, F_DELETE, N_VEHICLE_PED_IS_IN, ped[0], ped[1], g_last[0], g_last[1]};
    if ((st = call("delete", g_cave, a, 8, r))) return call_error(st);
    if (r[0] == 2) return SP_IN_USE;
    g_last[0] = g_last[1] = 0;
    return r[0] == 1 ? SP_DELETED : SP_NONE;
}

// A vehicle at a place of its own, for more than one at a time.
enum spawn_code make_car(uint64_t model, const struct place *at, float heading, uint64_t ref[2]) {
    struct pool p; uint64_t r[3]; int asked = 0, st;
    for (double end = phone_now() + LOAD_S; !asked; usleep(100000)) {
        if (stopped()) return SP_CANCELLED;
        if (phone_now() > end) return SP_NOT_LOADED;
        if (read_pool(&p, g_before)) return SP_NOT_READY;
        uint64_t a[7] = {1, F_CREATE, model, bits(at->x), bits(at->y), bits(at->z), bits(heading)};
        st = call("create", g_cave, a, 7, r);
        if (st == PHONE_NATIVE_TIMEOUT) asked = 2;
        else if (st) return call_error(st);
        else if ((uint32_t)r[0] == 5 && (uint32_t)r[1] != UINT32_MAX) asked = 1;
        else if ((uint32_t)r[0] != 1) return SP_REFUSED;
    }
    for (double end = phone_now() + (asked == 2 ? 2 : 4); phone_now() < end; usleep(100000)) {
        uint64_t entity; uint32_t handle;
        if (stopped()) return SP_CANCELLED;
        if (find_new(model, at, &entity, &handle) != 1) continue;
        uint64_t a[4] = {2, F_MAKE_REF, entity, handle};
        if (call("ref", g_cave, a, 4, r) || r[2] != 1) return SP_NOT_SEEN;
        ref[0] = r[0]; ref[1] = r[1];
        return SP_OK;
    }
    return SP_NOT_SEEN;
}

static int get_in(void) {
    uint64_t ped[3], r[3];
    for (int k = 0; k < 4 && !stopped(); k++) {
        usleep(400000);     // it has to land first; then, between tries, the player has to get seated
        if (call("PLAYER_PED_ID", g_player_id, NULL, 0, ped) || (!ped[0] && !ped[1])) return 0;
        uint64_t in[3] = {ped[0], ped[1], 0};
        if (!call("VEHICLE_PED_IS_IN", N_VEHICLE_PED_IS_IN, in, 3, r) && r[0] == g_last[0] && r[1] == g_last[1]) return 1;
        if (k == 3) break;
        uint64_t a[5] = {ped[0], ped[1], g_last[0], g_last[1], (uint64_t)-1};    // -1: the driver's seat
        if (call("PUT_IN_SEAT", N_PUT_IN_SEAT, a, 5, r)) return 0;
    }
    return 0;
}

static enum spawn_code deliver(const struct spawn_job *j) {
    struct place me, at; struct pool p;
    uint64_t r[3]; int st, asked = 0;
    for (double end = phone_now() + LOAD_S; !asked; usleep(100000)) {
        if (stopped()) return SP_CANCELLED;
        if (phone_now() > end) return SP_NOT_LOADED;
        if (player_place(&me) || read_pool(&p, g_before)) return SP_NOT_READY;    // (each time: the player may be walking)
        float far = j->big ? 14.0f : 6.0f;
        at = (struct place){me.x + me.fx * far, me.y + me.fy * far, me.z - 0.9f, 0, 0};
        float heading = atan2f(-me.fx, me.fy) + 1.5707964f;     // side on, so the doors face the player
        if (heading > 3.1415927f) heading -= 6.2831853f;
        uint64_t a[7] = {1, F_CREATE, j->model, bits(at.x), bits(at.y), bits(at.z), bits(heading)};
        st = call("create", g_cave, a, 7, r);
        if (st == PHONE_NATIVE_TIMEOUT) asked = 2;      // it may have run after all: look before giving up
        else if (st) return call_error(st);
        else if ((uint32_t)r[0] == 5 && (uint32_t)r[1] != UINT32_MAX) asked = 1;
        else if ((uint32_t)r[0] != 1) { phone_log("create: status %d, result %d", (int)r[0], (int)r[1]); return SP_REFUSED; }
    }
    for (double end = phone_now() + (asked == 2 ? 2 : APPEAR_S); phone_now() < end; usleep(100000)) {
        uint64_t entity; uint32_t handle;
        if (stopped()) return SP_CANCELLED;
        if (find_new(j->model, &at, &entity, &handle) != 1) continue;
        uint64_t a[4] = {2, F_MAKE_REF, entity, handle};
        if (call("ref", g_cave, a, 4, r) || r[2] != 1) { phone_log("no reference to %#x", handle); return SP_OK; }   // there, but we can't manage it
        g_last[0] = r[0]; g_last[1] = r[1];
        int missing = 0;
        if (j->build.n) { usleep(300000); missing = tune_apply(g_last, &j->build); }
        int inside = j->get_in && j->big != 2 && get_in();
        return missing ? SP_PARTLY : inside ? SP_INSIDE : SP_OK;
    }
    return asked == 2 ? SP_AWAY : SP_NOT_SEEN;
}

void *spawn_run(void *arg) {
    struct spawn_job *j = arg;
    if ((j->code = setup()) != SP_OK) return NULL;
    uint64_t old[2] = {0, 0};
    if (j->op == SPAWN_BRING) {      // the same car anew, here; then the old one goes
        if ((j->code = car_far(old, &j->build)) != SP_OK) return NULL;
        j->model = j->build.model; j->replace = 0; j->big = 0;
        for (int i = 0; i < NVEHICLES; i++) if (VEHICLES[i].hash == j->model) j->big = VEHICLES[i].big;
    }
    if (j->op == SPAWN_DELETE) { j->code = delete_last(); return NULL; }
    if (j->replace) {      // one the player sits in stays, and is forgotten
        enum spawn_code c = delete_last();
        if (c != SP_DELETED && c != SP_NONE && c != SP_IN_USE) { j->code = c; return NULL; }
    }
    uint64_t a[2] = {j->model, 0}, r[3];
    int st = call("REQUEST_MODEL", N_REQUEST_MODEL, a, 2, r);
    j->code = st ? call_error(st) : deliver(j);
    if ((!st || st == PHONE_NATIVE_TIMEOUT) && phone_game_pid() == g_pid) call("RELEASE_MODEL", N_RELEASE_MODEL, a, 2, r);
    if (j->op == SPAWN_BRING && (j->code == SP_OK || j->code == SP_INSIDE || j->code == SP_PARTLY)) delete_car(old);
    phone_log("model %#llx: result %d", (unsigned long long)j->model, j->code);
    return NULL;
}
