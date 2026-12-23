// Tying someone up the way the police do, putting them in the car, and the buyer who comes for them. A worker's work.
#pragma once
#include <stdint.h>
enum force_op { F_TIE, F_PUSH, F_OUT, F_PICKUP };
struct force_job { enum force_op op; uint64_t who[2]; int tied, family;     // who: zeros with F_TIE is whoever stands closest. out: who it was
    int ok, male; char why[56]; };
void *force_run(void *job);
