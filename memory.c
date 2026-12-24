#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "memory.h"
// how much it weighs (the lightest are forgotten first), and what it does to someone who's close: sleep, hope, fear, anger, trust in each other
static const struct { const char *text; int8_t heavy, sleep, hope, fear, anger, trust; } DOES[NWHAT] = {
    [M_TAKEN] = {"$N didn't come home", 100, 0, 0, 0, 0, 0}, [M_CALLED] = {"You called $A", 60, -25, -10, 45, 10, 0}, [M_ASKED] = {"You asked for %s", 20, -4, -3, 6, 5, -2},
    [M_NO] = {"$A said no", 15, -3, -5, 6, 3, -6}, [M_OFFER] = {"$A offered %s", 25, -2, 3, 2, 3, -3}, [M_YES] = {"$A agreed to pay %s", 70, -3, 18, 4, 0, -4}, [M_HEARD] = {"You let $A hear $m", 65, -12, 6, 16, 8, 2},
    [M_THREAT] = {"You threatened them", 70, -15, -12, 25, 20, -4}, [M_PHOTO] = {"You sent a photo", 75, -18, -8, 20, 15, 0}, [M_HURT] = {"You sent a photo of what you did", 90, -30, -20, 32, 32, -6}, [M_HUNGUP] = {"$A hung up", 60, -10, -12, 12, 6, -14},
    [M_POLICE] = {"$A called the police", 75, -8, 4, 14, 0, -10}, [M_PAID] = {"They paid %s", 85, 0, 8, 2, 14, -8}, [M_TRICK] = {"The money never came", 80, -8, -5, 14, 4, -10}, [M_BROKE] = {"You broke off the deal", 85, -14, -28, 20, 28, -10},
    [M_HOME] = {"$N was let go", 100, 12, 35, -18, 6, 4}, [M_FREE] = {"$N found the way back alone", 100, 8, 32, -10, 8, 2}, [M_SOLD] = {"$N was never seen again", 100, -25, -25, 35, 15, -12}, [M_DEAD] = {"$N died", 100, -30, -70, 0, 35, -15},
    [M_TIP] = {"Someone tipped off the police", 60, -4, 12, 4, 0, 0}, [M_WORD] = {"Word came back about $N", 40, -5, -3, 5, 2, -2}};
static int clamp(int v) { return v < 0 ? 0 : v > 100 ? 100 : v; }
static int feel(const struct household *h, const struct kin *k, int by, int much) {       // the closer, the more; and some can take more than others. Money has nothing to do with it
    int v = by * (30 + k->close) / 100; if (much) v = v * (140 - h->resilience * 7 / 10) / 100; return v;
}
static void drop_one(struct household *h) {                          // full: the lightest goes, the oldest of those. Never how it began
    int low = 1; for (int i = 2; i < h->nmoments; i++) if (h->moment[i].heavy < h->moment[low].heavy) low = i;
    memmove(h->moment + low, h->moment + low + 1, (size_t)(--h->nmoments - low) * sizeof *h->moment);
}
void remember(struct household *h, enum what what, int sum, long now) {
    if (h->nkin < 2 || (unsigned)what >= NWHAT) return;
    if (what == M_TAKEN) { h->taken = now; h->nmoments = 0; }
    if (h->nmoments == MOMENTS) drop_one(h);
    h->moment[h->nmoments++] = (struct moment){.when = now, .what = (int)what, .who = strstr(DOES[what].text, "$A") ? 0 : -1, .heavy = DOES[what].heavy, .sum = sum};
    static const uint8_t ENDS[NWHAT] = {[M_HOME] = O_HOME, [M_FREE] = O_FREE, [M_SOLD] = O_SOLD, [M_DEAD] = O_DEAD};
    if (ENDS[what]) { h->outcome = (enum outcome)ENDS[what]; h->ended = now; }
    for (int i = 0; i < h->nkin; i++) {
        struct kin *k = &h->kin[i]; int sleep = DOES[what].sleep, hope = DOES[what].hope, fear = DOES[what].fear, anger = DOES[what].anger, bad = hope < 0;
        switch (k->nature) {
        case RAW: anger = anger * 9 / 5; fear = fear * 2 / 3; break;
        case HOPEFUL: if (bad) hope /= 2; break;
        case WORRIER: fear = fear * 3 / 2; sleep = sleep * 3 / 2; break;
        case DENIER: if (h->nmoments < 8) { fear /= 3; sleep /= 2; hope /= 2; } break;       // at first
        case QUIET: anger /= 2; sleep = sleep * 5 / 4; break;
        default: break;                          // PRACTICAL
        }
        k->sleep = clamp(k->sleep + feel(h, k, sleep, sleep < 0)); k->hope = clamp(k->hope + feel(h, k, hope, bad)); k->fear = clamp(k->fear + feel(h, k, fear, fear > 0)); k->anger = clamp(k->anger + feel(h, k, anger, anger > 0));
        k->trust = clamp(k->trust + DOES[what].trust * (h->fight < 6 ? 3 : 2) / 2);          // old quarrels don't help
    }
}
int day_of(const struct household *h, long when) { long d = (when - h->taken) / 3600; return d < 0 ? 1 : d > 9998 ? 9999 : (int)d + 1; }
void moment_text(const struct household *h, const struct moment *m, char *out, size_t n) {
    char t[96], c[24], d[16]; int len = snprintf(d, sizeof d, "%d", m->sum), k = 0; c[k++] = '$';
    for (int i = 0; i < len; i++) { if (i && (len - i) % 3 == 0) c[k++] = ','; c[k++] = d[i]; }
    c[k] = 0; const char *f = DOES[m->what].text, *p = strstr(f, "%s");
    if (p) snprintf(t, sizeof t, "Day %d.  %.*s%s%s", day_of(h, m->when), (int)(p - f), f, c, p + 2); else snprintf(t, sizeof t, "Day %d.  %s", day_of(h, m->when), f);
    household_text(h, t, 0, 1, out, n);
}
const char *kin_now(const struct household *h, int who) {
    const struct kin *k = &h->kin[who];
    if (h->nmoments < 2) return k->age > 66 ? "At home" : k->nature == WORRIER ? "Has called twice" : "Doesn't know yet";
    if (h->outcome == O_DEAD) return k->close < 30 ? "Sent flowers" : k->anger > 60 ? "Won't come to the door" : k->sleep < 30 ? "Sits in the kitchen" : "Making the calls";
    if (k->close < 25 && k->fear < 45) return "Back at work";
    if (k->trust < 12) return "Staying somewhere else";
    if (k->anger > 65) return k->nature == RAW ? "Out looking" : "Not talking";
    if (k->sleep < 20) return "Hasn't slept";
    if (k->hope < 20) return "Stopped asking";
    if (k->fear > 65) return h->outcome == O_HOME || h->outcome == O_FREE ? "Checks the locks" : "By the phone";
    return k->nature == PRACTICAL ? "Making lists" : k->nature == DENIER ? "Says it's nothing" : k->nature == HOPEFUL ? "Left the light on" : k->nature == QUIET ? "Says very little" : "Can't sit still";
}

// ---- families.txt: H a family, then its K people and M moments. Tabs between, a name last. X: a line of app.c's ----
#define HEAD "families1"
static void put(FILE *f, const struct household *h, int cur) {
    fprintf(f, "H\t%d\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%ld\t%ld\t%s\n", cur, h->seed, h->age, h->male, h->kind, h->means, h->bond, h->resilience, h->fight, h->home, h->girl, h->boy, (int)h->outcome, h->taken, h->ended, h->name);
    for (int i = 0; i < h->nkin; i++) { const struct kin *k = &h->kin[i]; fprintf(f, "K\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n", k->tie, k->male, k->age, k->nature, k->style, k->work, k->close, k->sleep, k->hope, k->fear, k->anger, k->trust, k->name); }
    for (int i = 0; i < h->nmoments; i++) { const struct moment *m = &h->moment[i]; fprintf(f, "M\t%ld\t%d\t%d\t%d\t%d\n", m->when, m->what, m->who, m->heavy, m->sum); }
}
int memory_save(const char *dir, const struct household *home, int n, const struct household *cur, const char *extra) {
    char a[256], b[256]; snprintf(a, sizeof a, "%s/families.txt.new", dir); snprintf(b, sizeof b, "%s/families.txt", dir);
    FILE *f = fopen(a, "w"); if (!f) return 0;
    fputs(HEAD "\n", f); if (cur) put(f, cur, 1);
    if (extra) fputs(extra, f);
    for (int i = 0; i < n; i++) put(f, &home[i], 0);
    int bad = ferror(f) | fflush(f) | fsync(fileno(f)); bad |= fclose(f);
    if (bad || rename(a, b)) { remove(a); return 0; }
    return 1;
}
static void done(struct household *h, int cur, struct household *home, int *n, int max, struct household *now) {      // a whole family was read: keep it if it makes sense
    if (h->seed && household_ok(h) && h->nmoments) { if (cur) *now = *h; else if (*n < max) home[(*n)++] = *h; }
    memset(h, 0, sizeof *h);
}
int memory_load(const char *dir, struct household *home, int max, struct household *cur, char extra[EXTRA]) {
    char p[256], line[256]; int n = 0, is = 0; size_t used = 0; static struct household h;
    memset(cur, 0, sizeof *cur); memset(&h, 0, sizeof h); extra[0] = 0; snprintf(p, sizeof p, "%s/families.txt", dir);
    FILE *f = fopen(p, "r"); if (!f) return 0;
    if (!fgets(line, sizeof line, f) || strcmp(line, HEAD "\n")) {       // not ours, or from a later version: put it aside, don't write over it
        char q[256]; fclose(f); snprintf(q, sizeof q, "%s/families.txt.old", dir); rename(p, q); return 0;
    }
    while (fgets(line, sizeof line, f)) {
        size_t len = strlen(line); if (!len || line[len - 1] != '\n') break;                // cut off halfway
        if (line[0] == 'H') {
            done(&h, is, home, &n, max, cur); int o = 0;
            if (sscanf(line, "H\t%d\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%ld\t%ld\t%39[^\n]", &is, &h.seed, &h.age, &h.male, &h.kind, &h.means, &h.bond, &h.resilience, &h.fight, &h.home, &h.girl, &h.boy, &o, &h.taken, &h.ended, h.name) != 16) memset(&h, 0, sizeof h);
            else h.outcome = o < 0 || o >= NOUTCOMES ? O_OPEN : (enum outcome)o;
        } else if (line[0] == 'K' && h.seed && h.nkin < KINS) {
            struct kin k = {0};
            if (sscanf(line, "K\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%11[^\n]", &k.tie, &k.male, &k.age, &k.nature, &k.style, &k.work, &k.close, &k.sleep, &k.hope, &k.fear, &k.anger, &k.trust, k.name) == 13) h.kin[h.nkin++] = k;
        } else if (line[0] == 'M' && h.seed && h.nmoments < MOMENTS) {
            struct moment m = {0};
            if (sscanf(line, "M\t%ld\t%d\t%d\t%d\t%d", &m.when, &m.what, &m.who, &m.heavy, &m.sum) == 5 && m.what >= 0 && m.what < NWHAT && m.who >= -1 && m.who < KINS) h.moment[h.nmoments++] = m;
        } else if (line[0] == 'X' && used + len < EXTRA) { memcpy(extra + used, line, len + 1); used += len; }
    }
    done(&h, is, home, &n, max, cur); fclose(f); return n;
}
