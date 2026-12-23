// The game side of Mechanic: everything here runs on a phone_job worker, never on the app loop.
#pragma once
#include <stdint.h>

#define TOKENS_MAX 256
// Everything fitted to one car: the game's own ids of its parts and paint.
struct build { uint64_t model; int n; uint32_t token[TOKENS_MAX]; };

enum spawn_op { SPAWN_VEHICLE, SPAWN_DELETE, SPAWN_BRING };
enum spawn_code {
    SP_OK, SP_INSIDE,        // delivered; and the player sits in it
    SP_DELETED, SP_NONE,     // the last vehicle is gone; there was none
    SP_IN_USE,               // not deleted: the player is in it
    SP_NOT_READY,            // no game, still loading, or no player yet
    SP_WRONG_GAME,           // the game's code isn't what this version expects
    SP_HOST,                 // FruitBasket can't run our code (too old, or it refused)
    SP_AWAY,                 // the phone went away or the game was paused, so the call never ran
    SP_NOT_LOADED,           // the model didn't stream in in time
    SP_REFUSED,              // the game said no
    SP_NOT_SEEN,             // asked for, but no new vehicle turned up
    SP_CANCELLED,
    SP_PARTLY,               // delivered, but not every part of its tuning went on
    SP_DONE,                 // a workshop job is done
    SP_NO_CAR,               // the player isn't in or near a car
    SP_CAR_GONE,             // the car the workshop was opened for is gone
    SP_NO_PARTS,             // the game's parts tables can't be read
    SP_SLOW,                 // it took too long and was given up
};
struct spawn_job {
    enum spawn_op op;
    uint64_t model;
    int big, get_in, replace;
    struct build build;      // n > 0: put these on once it has arrived
    enum spawn_code code;    // the result
};
void *spawn_run(void *job);  // phone_job work: fills in job->code, returns NULL
