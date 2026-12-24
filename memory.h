// What was done to a family, and what it did to them. It's kept, whatever the game or the app does: families.txt
#pragma once
#include "household.h"
enum what { M_TAKEN, M_CALLED, M_ASKED, M_NO, M_OFFER, M_YES, M_HEARD, M_THREAT, M_PHOTO, M_HURT, M_HUNGUP, M_POLICE, M_PAID, M_TRICK, M_BROKE, M_HOME, M_FREE, M_SOLD, M_DEAD, M_TIP, M_WORD, NWHAT };      // (kept in a file: new ones go at the end)
void remember(struct household *h, enum what what, int sum, long now);
int day_of(const struct household *h, long when);                     // 1 is the day they went missing. An hour here is a day for them
void moment_text(const struct household *h, const struct moment *m, char *out, size_t n);
const char *kin_now(const struct household *h, int who);              // how someone is, the way a stranger would see it
#define EXTRA 512
// home[0..n): the ones that are over, the latest first. cur: the one that's still going on, or NULL. extra: lines kept as they are (app.c's)
int memory_save(const char *dir, const struct household *home, int n, const struct household *cur, const char *extra);       // 1 saved
int memory_load(const char *dir, struct household *home, int max, struct household *cur, char extra[EXTRA]);                 // how many. cur->seed 0: none
