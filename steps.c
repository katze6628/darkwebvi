#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "phone.h"
#include "steps.h"
static struct { char what[32], said[40]; } g_step[NSTEPS]; static volatile unsigned g_n;
void step(const char *what, const char *fmt, ...) {
    unsigned k = g_n % NSTEPS; va_list v;
    snprintf(g_step[k].what, sizeof g_step[k].what, "%s", what); va_start(v, fmt); vsnprintf(g_step[k].said, sizeof g_step[k].said, fmt, v); va_end(v);
    phone_log("%s: %s", g_step[k].what, g_step[k].said); g_n = g_n + 1;
}
int step_at(int i, const char **what, const char **said) {
    unsigned n = g_n; if (i < 0 || i >= NSTEPS || (unsigned)i >= n) return 0;
    unsigned k = (n - 1 - (unsigned)i) % NSTEPS; *what = g_step[k].what; *said = g_step[k].said; return 1;
}
