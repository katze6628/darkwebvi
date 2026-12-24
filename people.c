#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "people.h"
#include "phone.h"
#include "steps.h"
// GTA VI 01.002.001 (the list and what's in it: GTA VI Web Menu; making a reference is what Mechanic does for cars)
#define D_PEOPLE   0xe0ece80ull      // -> {objects, u32 size, u32 how many, .., +0x20: u32 state per slot, +0x28: u32 the bits of one in use}
#define F_MAKE_REF 0xc962f0ull       // (entity, ref *, 2)
#define MOST 8192
static int rd(uint64_t at, void *b, uint32_t n) { return phone_game_read(at, b, n) != PHONE_GAME_OK; }
static int nearer(const void *a, const void *b) { float x = ((const struct someone *)a)->away, y = ((const struct someone *)b)->away; return x < y ? -1 : x > y; }
int people_near(struct someone *out, int most, float metres) {
    static uint32_t state[MOST]; static struct someone all[256]; uint64_t at, me, slot = phone_sym("PLAYER_PED_PTR"), objects, states; uint8_t h[0x30], e[0xa0]; uint32_t size, count, mask, id; int n = 0, live = 0;
    struct place_job here = {0}; place_read(&here);
    if (here.code != G_OK || !slot || rd(slot, &me, 8)) { step("Where you are", "can't read it (%d)", here.code); return -1; }
    if (rd(D_PEOPLE, &at, 8) || !at || rd(at, h, sizeof h)) { step("People", "no list"); return -1; }
    memcpy(&objects, h, 8); memcpy(&size, h + 8, 4); memcpy(&count, h + 12, 4); memcpy(&states, h + 0x20, 8); memcpy(&mask, h + 0x28, 4);
    if (!objects || !states || !mask || size < 0xa0 || size > 0x10000 || !count || count > MOST) { step("People", "strange list %#x %u", size, count); return -1; }
    for (uint32_t k = 0; k < count; k += 1024) if (rd(states + k * 4, state + k, (count - k < 1024 ? count - k : 1024) * 4)) { step("People", "can't read the list"); return -1; }
    float fx = -sinf(here.at.heading), fy = cosf(here.at.heading);
    for (uint32_t i = 0; i < count && n < 256; i++) {
        uint64_t p = objects + (uint64_t)i * size; int16_t s[2]; float x[3];
        if ((~state[i] & mask) || p == me || rd(p, e, sizeof e)) continue;
        memcpy(&id, e + 0x9c, 4); if (e[0x30] != 3 || (id & 0x1ffff) != i) continue;
        live++; memcpy(x, e + 0x70, 12); memcpy(s, e + 0x7c, 4); x[0] += 32.0f * s[0]; x[1] += 32.0f * s[1];
        float dx = x[0] - here.at.x, dy = x[1] - here.at.y, dz = x[2] - here.at.z, d = sqrtf(dx * dx + dy * dy + dz * dz), flat = hypotf(dx, dy);
        if (!(d <= metres)) continue;
        all[n++] = (struct someone){p, id, x[0], x[1], x[2], d, flat < 0.1f ? 0 : acosf(fmaxf(-1, fminf(1, (dx * fx + dy * fy) / flat)))};
    }
    qsort(all, (size_t)n, sizeof *all, nearer); if (n > most) n = most;
    memcpy(out, all, (size_t)n * sizeof *all);
    if (!live) step("People", "nobody on the list of %u", count);
    return n;
}
static struct { uint64_t ref[2], entity; uint32_t id; } g_met[32]; static unsigned g_nmet;       // who we made a reference to
static int at(uint64_t entity, uint32_t id, float p[3]) {
    uint8_t e[0xa0]; int16_t s[2]; uint32_t now;
    if (rd(entity, e, sizeof e)) return 0;
    memcpy(&now, e + 0x9c, 4); if (e[0x30] != 3 || now != id) return 0;
    memcpy(p, e + 0x70, 12); memcpy(s, e + 0x7c, 4); p[0] += 32.0f * s[0]; p[1] += 32.0f * s[1]; return 1;
}
int people_where(const uint64_t ref[2], float p[3]) {
    static struct someone all[40]; uint64_t r[2];
    for (int i = 0; i < 32; i++) if (g_met[i].entity && g_met[i].ref[0] == ref[0] && g_met[i].ref[1] == ref[1] && at(g_met[i].entity, g_met[i].id, p)) return 1;
    int n = people_near(all, 40, 40);                              // someone we got another way: look through who's around
    for (int i = 0; i < n; i++) if (people_ref(&all[i], r) && r[0] == ref[0] && r[1] == ref[1]) { p[0] = all[i].x; p[1] = all[i].y; p[2] = all[i].z; return 1; }
    return 0;
}
int people_ref(const struct someone *p, uint64_t ref[2]) {
    uint64_t cave, a[3] = {F_MAKE_REF, p->entity, p->id}, r[3] = {0}; uint8_t b[4]; enum game_code c = cave_at(&cave);
    if (c != G_OK) { step("Our code", "isn't in (%d)", c); return 0; }
    if (rd(F_MAKE_REF, b, 4) || !b[0] || b[0] == 0xcc) { step("Reference", "other code"); return 0; }
    int st = phone_native(cave, a, 3, r, PHONE_NATIVE_WAIT(5) | PHONE_NATIVE_ANY_TIME);
    if (st || r[2] != 1 || (!r[0] && !r[1])) { step("Reference", "didn't get one (%d, %d)", st, (int)r[2]); return 0; }
    ref[0] = r[0]; ref[1] = r[1];
    for (int i = 0; i < 32; i++) if (g_met[i].entity == p->entity && g_met[i].id == p->id) { g_met[i].ref[0] = r[0]; g_met[i].ref[1] = r[1]; return 1; }
    unsigned k = g_nmet++ % 32; g_met[k].ref[0] = r[0]; g_met[k].ref[1] = r[1]; g_met[k].entity = p->entity; g_met[k].id = p->id;
    return 1;
}
