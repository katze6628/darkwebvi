// What became of them. Everyone in it is an adult and made up; nothing sexual, ever. It's told, never shown.
#pragma once
#include <stddef.h>
#include <stdint.h>
#define STAGES 4                                   // where they went, how it goes, who stayed behind, how it ends
struct sale { char name[40], to[24]; uint32_t seed; int age, male, sum, home, told, tipped, seen; long when; };     // home: the family got them back. told: how much of it is known
int stages_by(const struct sale *s, long now);     // how much is known by now
const char *fate_of(const struct sale *s);         // in a word or two, for the list
int saved(const struct sale *s);                   // 1 found alive, 0 not (or not yet known)
void story(const struct sale *s, int stage, char *out, size_t n);
