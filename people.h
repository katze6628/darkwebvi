// Everyone around, from the game's own list of people. It only reads, apart from making a reference to one of them.
#pragma once
#include <stdint.h>
#include "money.h"
struct someone { uint64_t entity; uint32_t id; float x, y, z, away, off; };     // away: metres from the player. off: radians from where they face
int people_near(struct someone *out, int most, float metres);      // the nearest first; -1: the list can't be read
int people_where(const uint64_t ref[2], float p[3]);        // where someone is now. 1: found them
int people_ref(const struct someone *p, uint64_t ref[2]);          // what the game's functions take. 1: got it
