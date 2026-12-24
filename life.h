// Small things that make someone more than a thing on the ground: they look at you, make a sound, sweat. None of it is
// sure to work, so each is tried first, and only kept when the player says they saw it.
#pragma once
#include "watch.h"
enum life { L_LOOK, L_VOICE, L_SWEAT, NLIVES };
struct life_job {
    enum life op; struct who who; int way, trying;     // in. way: which way of doing it (it worked before). trying: go through them all
    int ok;                                            // out: 1 the game says it did, 0 it didn't, -1 the game doesn't say
};
void *life_run(void *job);
