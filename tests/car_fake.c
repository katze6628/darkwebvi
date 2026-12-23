// The car code (car/) is Mechanic's and is tested there against a stand-in game. Here only what force.c asks of it.
#include <assert.h>
#include <string.h>
#include "../car/game.h"
int g_pid = 3, g_any_time, fake_no_room, fake_vans, fake_gone; uint64_t g_last[2], fake_model; struct place fake_car, fake_me;
enum spawn_code setup(void) { return SP_OK; }
int player_place(struct place *p) { *p = fake_me; return 0; }
int car_where(const uint64_t ref[2], struct place *p) { if (ref[1] != 9) return -1; *p = fake_car; return 0; }
int delete_car(const uint64_t ref[2]) { fake_gone++; return 1; }
void *spawn_run(void *arg) {
    struct spawn_job *j = arg; assert(j->op == SPAWN_VEHICLE && !j->get_in && !j->replace && !g_any_time);
    if (fake_no_room) { j->code = SP_NOT_SEEN; return NULL; }
    fake_vans++; fake_model = j->model; g_last[0] = 0x3000 + (uint64_t)fake_vans; g_last[1] = 9; j->code = SP_OK; return NULL;
}
