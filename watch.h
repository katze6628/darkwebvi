// Who the player carries, and where they are. It only asks the game: nothing here changes anything.
#pragma once
#include <stdint.h>
#include "money.h"
struct who { uint64_t a, b; };                  // a handle: zeros is nobody
enum { SAW_CARRY, SAW_FIGHT, SAW_THERE, SAW_DEAD, SAW_CAR, SAW_HELD, SAW_OUT, NSAW };
struct watch_job {
    enum game_code code; struct who victim;     // in: who to look at (or nobody)
    int mine;                                   // in: 1: only them. 0: whoever is in the player's hands comes first
    struct who hands, foe;                      // out: the person in the player's hands; the one they're fighting
    struct who car;                             // out: the car they're in, or nobody's
    int there, dead, in_car, held, male;        // out: the victim. held: by the player. -1: the game didn't say
    int saw[NSAW];                              // out: every answer, for the Check page. -1: not asked, -2: not the code we know
};
void *watch_run(void *job);
