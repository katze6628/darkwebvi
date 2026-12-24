// What someone says to you while you have them, and what's in their wallet. It all follows from who's waiting for them.
#pragma once
#include "household.h"
#define ENOUGH 12                                  // after this many times they've stopped talking
int words_next(const struct household *h, int count, uint32_t *said, int rough, int bagged, uint32_t rnd, char *out, size_t n);       // count: how often they've spoken. 0: they say nothing
enum paper { P_LICENCE, P_RECEIPT, P_DRAWING, P_SHOPPING, P_STRIP, P_TICKETS, NPAPERS };
int wallet(const struct household *h, enum paper out[NPAPERS]);       // how many things
void paper_text(const struct household *h, enum paper p, char *out, size_t n);
