#include <string.h>
#include "market.h"
const char *const EYES[NEYES] = {"Brown", "Blue", "Green", "Gray"}, *const SHAPE[NSHAPES] = {"Fit", "Average", "Couch potato"}, *const BLOOD[8] = {"O+", "A+", "B+", "O-", "A-", "AB+", "B-", "AB-"};
enum { ACCOUNTANT, TELEMARKETER, INFLUENCER, REALTOR, PLUMBER, COACH, LAWYER, BARISTA, SECURITY, MAGICIAN, NJOBS };
const char *const JOB[] = {"Accountant", "Telemarketer", "Influencer", "Realtor", "Plumber", "Life coach", "Lawyer", "Barista", "Security guard", "Magician"};
static uint32_t roll(uint32_t *s, uint32_t n) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; *s = x; return (x >> 4) % n; }
void person_make(struct person *p, uint32_t s, int male) {
    s = s ? s : 1; for (int i = 0; i < 4; i++) roll(&s, 2);
    p->age = 21 + (int)(roll(&s, 25) + roll(&s, 25)); p->cm = (male ? 166 : 154) + (int)roll(&s, 26);
    p->shape = (int)roll(&s, NSHAPES); p->kg = (p->cm - 100) * (p->shape == SHAPE_FIT ? 95 : p->shape == SHAPE_AVERAGE ? 110 : 150) / 100 + (int)roll(&s, 9) - 4;
    p->eyes = (int)roll(&s, NEYES); p->blood = (int)roll(&s, 8); p->job = (int)roll(&s, NJOBS);
}
// Each wants something else. wants() is how much of it this one has: 0..3
static const struct { const char *name, *line; } WHO[] = {
    {"SwampCult", "Green eyes. The swamp insists"}, {"IslandHunts", "Must be fit. We give a head start"}, {"BloodCEO", "O-negative. I plan to live forever"},
    {"CallCenter9", "Has to love phones. No breaks"}, {"MarsColony1", "Under 70 kg. Fuel is expensive"}, {"PyramidQueen", "Believes anything. Bottom floor open"},
    {"SumoCircuit", "Over 90 kg, please"}, {"RealityLeo", "Annoying on camera. Season 3 needs a cast"}, {"CryoDaddy", "Over 50. Freezer 12 is empty"}, {"TaxDodger", "Need someone who can do books"}};
enum { NWHO = sizeof WHO / sizeof *WHO };
static int wants(int who, const struct person *p) {
    switch (who) {
    case 0: return p->eyes == EYES_GREEN ? 3 : 0;
    case 1: return p->shape == SHAPE_FIT ? 2 + (p->age < 40) : 0;
    case 2: return p->blood == 3 ? 3 : p->blood == 4 || p->blood >= 6 ? 1 : 0;
    case 3: return p->job == TELEMARKETER ? 3 : p->job == REALTOR || p->job == BARISTA ? 2 : 1;
    case 4: return p->kg < 60 ? 3 : p->kg < 70 ? 2 : 0;
    case 5: return p->job == COACH || p->job == INFLUENCER ? 3 : p->age < 30 ? 2 : 1;
    case 6: return p->kg > 105 ? 3 : p->kg > 90 ? 2 : 0;
    case 7: return p->job == INFLUENCER || p->job == MAGICIAN || p->job == LAWYER ? 3 : 1;
    case 8: return p->age > 60 ? 3 : p->age > 50 ? 2 : 0;
    default: return p->job == ACCOUNTANT ? 3 : p->job == LAWYER ? 2 : 0;
    }
}
static void pick(struct auction *a, uint32_t seed, int n) {
    int order[16]; memset(a, 0, sizeof *a); a->rng = seed ? seed : 1; a->top = -1; for (int i = 0; i < 4; i++) roll(&a->rng, 2);
    for (int i = 0; i < n; i++) order[i] = i;
    for (int i = 0; i < NBIDDERS; i++) { int k = i + (int)roll(&a->rng, (uint32_t)(n - i)), t = order[i]; order[i] = order[k]; order[k] = t; a->b[i].who = order[i]; }
}
static void trust(struct auction *a, struct bidder *b) {          // the worse the rating, the more they offer, and the less they pay
    static const uint8_t ODDS[10] = {1, 2, 2, 3, 3, 4, 4, 5, 5, 5}, SCAM[6] = {0, 70, 45, 25, 10, 0};
    b->rating = ODDS[roll(&a->rng, 10)]; b->scam = roll(&a->rng, 100) < SCAM[b->rating]; b->most = b->most * (100 + (5 - b->rating) * 8) / 100 / 50 * 50;
}
void auction_people(struct auction *a, const struct person *p, uint32_t seed, int photo) {
    pick(a, seed, NWHO);
    for (int i = 0; i < NBIDDERS; i++) { static const int BASE[4] = {1200, 3000, 6000, 10000}; struct bidder *b = &a->b[i]; b->most = BASE[wants(b->who, p)] * (80 + (int)roll(&a->rng, 41)) / 100 * (photo ? 5 : 4) / 4; trust(a, b); }
}
int auction_step(struct auction *a) {
    int can[NBIDDERS], n = 0, up = a->amount ? a->amount / 10 : 0; if (up < 50) up = 50;
    for (int i = 0; i < NBIDDERS; i++) if (i != a->top && a->b[i].most >= a->amount + up) can[n++] = i;
    if (!n) return -1;
    int who = can[roll(&a->rng, (uint32_t)n)], to = a->amount ? a->amount + up + a->amount * (int)roll(&a->rng, 40) / 100 : a->b[who].most * (25 + (int)roll(&a->rng, 25)) / 100;
    to = to / 50 * 50; if (to < a->amount + 50) to = a->amount + 50;
    if (to > a->b[who].most) to = a->b[who].most;
    a->top = who; a->amount = to;
    memmove(a->bid + 1, a->bid, sizeof a->bid - sizeof *a->bid); a->bid[0].who = who; a->bid[0].amount = to; if (a->nbids < NBIDS) a->nbids++;
    return who;
}
int auction_wait(struct auction *a) { return 4 + (int)roll(&a->rng, 8); }
const char *bidder_name(const struct auction *a, int i) { return WHO[a->b[i].who].name; }
const char *bidder_line(const struct auction *a, int i) { return WHO[a->b[i].who].line; }
