// The people someone leaves behind: who they are, what they do all day, and what was wrong before any of this.
// Nothing here touches the game. Everyone with a name is an adult, and made up; children are only ever spoken of.
#pragma once
#include <stddef.h>
#include <stdint.h>
enum tie { T_MOTHER, T_FATHER, T_PARTNER, T_BROTHER, T_SISTER, T_CHILD, T_COUSIN, T_AUNT, NTIES };        // T_CHILD: a grown one
enum nature { QUIET, PRACTICAL, RAW, HOPEFUL, WORRIER, DENIER, NNATURES };
enum style { SHORT_, FORMAL, RAMBLING, CALLS, NSTYLES };                              // how they write; CALLS: they'd rather ring
enum { NEED_GIRL = 1, NEED_BOY = 2, NEED_TWO = 4, NEED_CHILD = 8, NEED_MOTHER = 16, NEED_FATHER = 32, NEED_BROTHER = 64, NEED_SISTER = 128, NEED_COLD = 256, NEED_COUSIN = 512 };   // what a story says about them already
enum outcome { O_OPEN, O_SOLD, O_HOME, O_FREE, O_DEAD, NOUTCOMES };
#define KINS 5
#define MOMENTS 40
struct kin { char name[12]; int tie, male, age, nature, style, work, close; int sleep, hope, fear, anger, trust; };     // close and the rest: 0..100
struct moment { long when; int what, who, heavy, sum; };              // who: an index in kin, -1 nobody in particular
struct household {
    uint32_t seed; char name[40]; int age, male;                      // the one who's gone
    int kind, means, bond, resilience, fight, home, girl, boy;        // means: money. girl, boy: how old, 0 there isn't one. Money says nothing about how well they cope
    int nkin; struct kin kin[KINS];                                   // the first is the one who picks up the phone
    enum outcome outcome; long taken, ended;
    int nmoments; struct moment moment[MOMENTS];                      // the oldest first
};
void household_make(struct household *h, uint32_t seed, const char *name, int age, int male, int kind, int needs, int first);      // kind: enum family_kind. first: the tie of who picks up, -1 any
int household_ok(const struct household *h);                          // read from a file: does it make sense
const char *tie_word(const struct household *h, int who);             // mother, husband, daughter...
#define ABOUT 2
void household_about(const struct household *h, int which, char *out, size_t n);
void household_text(const struct household *h, const char *t, int a, int b, char *out, size_t n);       // $N the one who's gone, $m him/her, $s his/her, $A and $B two of the family
