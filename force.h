// Holding someone up, tying them up, the bag, the car, and the buyer who comes for them. A worker's work.
#pragma once
#include <stdint.h>
enum force_op { F_SCARE, F_TIE, F_HOLD, F_SIT, F_BAG, F_UNBAG, F_PUSH, F_OUT, F_PICKUP, F_FIND, F_GRAB, F_DROP };
struct force_job { enum force_op op; uint64_t who[2]; int tied, family;     // who: zeros with F_TIE is whoever stands closest. out: who it was
    float x, y;                                  // F_HOLD: where they were put. F_TIE and F_OUT: out, the same
    uint64_t car[2];                             // the last car the player was in. F_SIT: put them back in it if they got out
    float bx, by;                                // F_FIND: look around here. out: where the bag is, ok when there is one
    int high, turn;                              // the bag: 3 cm steps up, quarter turns
    int ok, male; char why[56]; };               // why is empty with F_SCARE: nobody is being aimed at
void *force_run(void *job);
