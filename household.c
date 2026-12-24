#include <stdio.h>
#include <string.h>
#include "family.h"
#include "household.h"
static uint32_t roll(uint32_t *s, uint32_t n) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; *s = x; return (x >> 4) % n; }
static int from(uint32_t *s, int lo, int hi) { return lo + (int)roll(s, (uint32_t)(hi - lo + 1)); }
static const char *const HIS[] = {"Paul", "Danny", "Walter", "Glenn", "Ruben", "Carl", "Felix", "Terry", "Isaac", "Joel", "Martin", "Neil", "Oscar", "Pete", "Simon", "Victor"};
static const char *const HERS[] = {"Denise", "Ruth", "Angela", "Joyce", "Maria", "Kelly", "Irene", "Teresa", "Beth", "Connie", "Elena", "Fran", "Grace", "Helen", "Wendy", "Vera"};
enum { NNAMES = 16 };
static const char *const WORK[] = {"works nights at a laundromat", "drives a school bus", "fixes boat engines", "does the books for a church", "stocks shelves before the store opens", "cuts hair in the front room", "teaches fourth grade", "is between jobs",
    "answers phones at a clinic", "cleans pools", "runs a food truck", "sorts mail", /* over 66: */ "is retired and up at five anyway", "keeps a vegetable garden", "does the crossword in pen"};
enum { NWORK = 12, NOLD = 3 };
// what was already there. $A picks up the phone, $B is another one of them. The first two are for families who aren't close
static const char *const FIGHT[] = {"$A and $N hadn't spoken in a year. Neither of them could tell you exactly why.", "$A and $N fought the week before. It was about nothing.",
    "$A and $B don't sit in the same room since the funeral.", "$A lent $B money. Nobody brings it up, and everybody knows how much.", "$A thinks $B always took $N's side.",
    "$B moved out in the spring. The spare key still hangs by the door.", "They eat together on Sundays. $N always came late.", "$B calls $A every morning at eight. It's mostly about the weather."};
enum { NFIGHT = sizeof FIGHT / sizeof *FIGHT };
static const char *const POORLY[] = {"The rent is two weeks behind.", "The car hasn't started since August."}, *const FAIRLY[] = {"They get by, most months.", "There's some money put aside for a roof."}, *const WELL[] = {"There's money. It has never been something they talk about.", "The house is paid off. Half the rooms are empty."};

static int can(int tie, int age) {
    switch (tie) { case T_MOTHER: return age <= 60; case T_FATHER: return age <= 56; case T_CHILD: return age >= 43; case T_AUNT: return age <= 55; default: return 1; }
}
static void join(struct household *h, uint32_t *s, int tie) {
    if (h->nkin >= KINS) return;
    struct kin *k = &h->kin[h->nkin]; int a = h->age; memset(k, 0, sizeof *k); k->tie = tie;
    switch (tie) {
    case T_MOTHER: k->age = a + from(s, 20, 32); break;
    case T_FATHER: k->male = 1; k->age = a + from(s, 21, 35); break;
    case T_PARTNER: k->male = roll(s, 10) ? !h->male : h->male; k->age = a + from(s, -6, 6); break;
    case T_BROTHER: k->male = 1; k->age = a + from(s, -9, 9); break;
    case T_SISTER: k->age = a + from(s, -9, 9); break;
    case T_CHILD: k->male = (int)roll(s, 2); k->age = from(s, 21, a - 22); break;
    case T_AUNT: k->age = a + from(s, 14, 28); break;
    default: k->male = (int)roll(s, 2); k->age = a + from(s, -10, 10); break;
    }
    if (k->age < 21) k->age = 21;
    for (int again = 1; again;) {               // a name nobody else here has
        const char *n = (k->male ? HIS : HERS)[roll(s, NNAMES)]; again = !strncmp(h->name, n, strlen(n));
        for (int i = 0; i < h->nkin; i++) again |= !strcmp(h->kin[i].name, n);
        snprintf(k->name, sizeof k->name, "%s", n);
    }
    k->nature = (int)roll(s, NNATURES); k->style = (int)roll(s, NSTYLES);
    for (int again = 1; again;) { k->work = k->age > 66 ? NWORK + (int)roll(s, NOLD) : (int)roll(s, NWORK); again = 0; for (int i = 0; i < h->nkin; i++) again |= h->kin[i].work == k->work && k->age <= 66; }
    static const uint8_t CLOSE[NTIES] = {75, 65, 80, 55, 60, 75, 35, 40};
    k->close = CLOSE[tie] + from(s, -20, 20); if (h->bond < 35) k->close /= 2;
    k->sleep = from(s, 60, 90); k->hope = from(s, 60, 90); k->fear = from(s, 5, 25); k->anger = from(s, 5, 25); k->trust = h->bond;
    h->nkin++;
}
static int has(const struct household *h, int tie) { for (int i = 0; i < h->nkin; i++) if (h->kin[i].tie == tie) return 1; return 0; }
void household_make(struct household *h, uint32_t seed, const char *name, int age, int male, int kind, int needs, int first) {
    uint32_t s = (seed ^ 0x6b43a9b5u) | 1; for (int i = 0; i < 4; i++) roll(&s, 2);
    memset(h, 0, sizeof *h); h->seed = seed; h->age = age; h->male = male; h->kind = kind; snprintf(h->name, sizeof h->name, "%s", name);
    int cold = kind == COLD || (needs & NEED_COLD);
    h->means = kind == POOR ? from(&s, 5, 25) : kind == COLD ? from(&s, 5, 95) : from(&s, 35, 95);
    h->bond = cold ? from(&s, 8, 32) : from(&s, 25, 95); h->resilience = from(&s, 15, 90);
    h->fight = cold ? (int)roll(&s, 2) : h->bond < 60 ? 2 + (int)roll(&s, 4) : 6 + (int)roll(&s, 2); h->home = (int)roll(&s, 2);
    if (age >= 28 && age <= 48) {               // still small
        if (needs & NEED_TWO) { h->boy = from(&s, 8, 9); h->girl = from(&s, 4, 6); }
        else if (needs & NEED_GIRL) h->girl = 7;
        else if (needs & NEED_BOY) h->boy = from(&s, 4, 6);
        else if (needs & NEED_CHILD) { h->girl = from(&s, 8, 9); h->boy = from(&s, 6, 7); }
    }
    static const struct { int need, tie; } MUST[] = {{NEED_MOTHER, T_MOTHER}, {NEED_FATHER, T_FATHER}, {NEED_BROTHER, T_BROTHER}, {NEED_SISTER, T_SISTER}, {NEED_COUSIN, T_COUSIN}, {NEED_TWO, T_PARTNER}};
    int want = from(&s, 2, cold ? 3 : KINS);
    if (first >= 0) join(h, &s, first);
    for (unsigned i = 0; i < sizeof MUST / sizeof *MUST; i++) if ((needs & MUST[i].need) && !has(h, MUST[i].tie)) join(h, &s, MUST[i].tie);
    while (h->nkin < want) { int t = (int)roll(&s, NTIES); if (can(t, age) && !has(h, t)) join(h, &s, t); }
    if (first < 0) { int i = (int)roll(&s, (uint32_t)h->nkin); struct kin k = h->kin[0]; h->kin[0] = h->kin[i]; h->kin[i] = k; }
    if (cold) { h->kin[0].close /= 2; h->kin[0].trust /= 2; }
}
static int in(int v, int lo, int hi) { return v >= lo && v <= hi; }
int household_ok(const struct household *h) {
    if (!h->name[0] || !in(h->age, 21, 120) || !in(h->male, 0, 1) || !in(h->kind, 0, NKINDS - 1) || !in(h->means, 0, 100) || !in(h->bond, 0, 100) || !in(h->resilience, 0, 100) || !in(h->fight, 0, NFIGHT - 1) || !in(h->home, 0, 1)
        || !in(h->girl, 0, 17) || !in(h->boy, 0, 17) || !in((int)h->outcome, 0, NOUTCOMES - 1) || !in(h->nkin, 2, KINS)) return 0;
    for (int i = 0; i < h->nkin; i++) {
        const struct kin *k = &h->kin[i];
        if (!k->name[0] || !in(k->tie, 0, NTIES - 1) || !in(k->male, 0, 1) || !in(k->age, 21, 120) || !in(k->nature, 0, NNATURES - 1) || !in(k->style, 0, NSTYLES - 1) || !in(k->work, 0, NWORK + NOLD - 1) || !in(k->close, 0, 100)
            || !in(k->sleep, 0, 100) || !in(k->hope, 0, 100) || !in(k->fear, 0, 100) || !in(k->anger, 0, 100) || !in(k->trust, 0, 100)) return 0;
    }
    return 1;
}
const char *tie_word(const struct household *h, int who) {
    static const char *const W[NTIES][2] = {{"mother", "father"}, {"mother", "father"}, {"wife", "husband"}, {"sister", "brother"}, {"sister", "brother"}, {"daughter", "son"}, {"cousin", "cousin"}, {"aunt", "uncle"}};
    const struct kin *k = &h->kin[who]; return k->tie == T_PARTNER && h->age < 26 ? k->male ? "boyfriend" : "girlfriend" : W[k->tie][k->male];
}
void household_text(const struct household *h, const char *t, int a, int b, char *out, size_t n) {
    size_t k = 0; if (!n) return;
    for (; *t && k + 1 < n; t++) {
        const char *w = NULL; char first[40];
        if (*t == '$') switch (t[1]) {
            case 'N': snprintf(first, sizeof first, "%.*s", (int)strcspn(h->name, " "), h->name); w = first; break;
            case 'm': w = h->male ? "him" : "her"; break; case 's': w = h->male ? "his" : "her"; break;
            case 'A': w = h->kin[a].name; break; case 'B': w = h->kin[b].name; break; default: break;
        }
        if (!w) { out[k++] = *t; continue; }
        for (; *w && k + 1 < n; w++) out[k++] = *w;
        t++;
    }
    out[k] = 0;
}
void household_about(const struct household *h, int which, char *out, size_t n) {
    char t[256];
    if (which) {
        int k = snprintf(t, sizeof t, "%s", FIGHT[h->fight]);
        if (h->girl && h->boy) snprintf(t + k, sizeof t - (size_t)k, " $N has a girl of %d and a boy of %d.", h->girl, h->boy); else if (h->girl || h->boy) snprintf(t + k, sizeof t - (size_t)k, " $N has a %s of %d.", h->girl ? "girl" : "boy", h->girl + h->boy);
    }
    else snprintf(t, sizeof t, "$A %s. $B %s. %s", WORK[h->kin[0].work], WORK[h->kin[1].work], (h->means < 30 ? POORLY : h->means < 65 ? FAIRLY : WELL)[h->home]);
    household_text(h, t, 0, 1, out, n);
}
