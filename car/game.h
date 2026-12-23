// What spawn.c and tune.c share. Worker side only (phone_job), like everything that touches the game.
#pragma once
#include <stdint.h>
#include "phone.h"
#include "spawn.h"

#define N_VEHICLE_PED_IS_IN 0x6eeeb50ull   // (ped, last?) -> vehicle
#define F_ENTITY_OF_REF     0xaccc70ull    // (ref *) -> entity

extern int g_pid;                          // the game everything kept belongs to
extern uint64_t g_cave, g_player_ptr, g_player_id;
extern int g_any_time;                     // calls go through with the phone put away too (living paint)
extern uint64_t g_last[2];                 // a script reference to the last vehicle delivered

static inline int rd(uint64_t at, void *buf, uint32_t n) { return phone_game_read(at, buf, n) != PHONE_GAME_OK; }
enum spawn_code setup(void);               // first in every job: SP_OK when the game can be called
int stopped(void);                         // the job was cancelled, or the game went away
int call(const char *what, uint64_t fn, const uint64_t *args, int argc, uint64_t ret[3]);   // PHONE_NATIVE_*
enum spawn_code call_error(int st);
struct code { const char *name; uint64_t at; int native; };
int code_is_there(const struct code *c, int n);
struct place { float x, y, z, fx, fy; };
enum spawn_code make_car(uint64_t model, const struct place *at, float heading, uint64_t ref[2]);   // its model is asked for already
int delete_car(const uint64_t ref[2]);     // 1 deleted, 0 it was gone, 2 the player is in it, -1 the call failed
void place_of(const uint8_t *entity, struct place *p);      // from an entity's first 0xa0 bytes
int player_place(struct place *p);
// tune.c
#define HUES 24
struct fit { uint64_t ref[2]; uint32_t token, pad; };
int fit_many(const struct fit *f, int n, int *there);       // in one go; PHONE_NATIVE_*; there: how many had their vehicle
int hue_tokens(int hue, uint32_t t[3]);                     // the game's paint for it on a car's three body colours (t NULL: only look them up). 0, or -1
int paints_of(const struct build *b, uint32_t t[10]);       // how many
enum spawn_code car_here(uint64_t ref[2], uint64_t *model); // the player's car
enum spawn_code car_far(uint64_t ref[2], struct build *b);   // the car the player was in last, however far; not the one they sit in
int car_where(const uint64_t ref[2], struct place *p);       // 0: it's there
int car_read(const uint64_t ref[2], struct build *b);       // what's on it, our paint too: 0, or -1
int tune_apply(const uint64_t ref[2], const struct build *b);   // how many parts didn't go on
