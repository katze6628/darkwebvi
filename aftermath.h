// What became of them. Everyone in it is an adult and made up; nothing sexual, ever. It's told, never shown.
#pragma once
#include <stddef.h>
#include <stdint.h>
#define STAGES 4                                   // where they went, how it goes, who stayed behind, how it ends
enum back { B_SOLD, B_PAID, B_FREE, B_DEAD };       // paid for and let go; got away, or let go for nothing; died
struct sale { char name[40], to[24]; uint32_t seed; int age, male, sum, home, told, tipped, seen; long when; };     // home: 0 sold, and else how it ended: enum back. told: how much of it is known
int stages_by(const struct sale *s, long now);     // how much is known by now
const char *fate_of(const struct sale *s);         // in a word or two, for the list
int saved(const struct sale *s);                   // 1 found alive, 0 not (or not yet known)
int family_needs(uint32_t seed, int age);         // what their story will say about the family: NEED_ bits of household.h
void story(const struct sale *s, int stage, char *out, size_t n);
