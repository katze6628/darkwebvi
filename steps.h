// What was tried, and what the game said: for the page that shows it.
#pragma once
#define NSTEPS 14
void step(const char *what, const char *fmt, ...) __attribute__((format(printf, 2, 3)));      // a new one, the latest first
int step_at(int i, const char **what, const char **said);       // 0: there isn't one
