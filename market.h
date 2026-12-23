// The auction: who's for sale, who bids, and how high. Nothing here touches the game. Everyone is an adult, and made up.
#pragma once
#include <stdint.h>
enum { EYES_BROWN, EYES_BLUE, EYES_GREEN, EYES_GRAY, NEYES };
enum { SHAPE_FIT, SHAPE_AVERAGE, SHAPE_COUCH, NSHAPES };
struct person { int age, kg, cm, eyes, shape, blood, job; };
extern const char *const EYES[NEYES], *const SHAPE[NSHAPES], *const BLOOD[8], *const JOB[];
void person_make(struct person *p, uint32_t seed, int male);
#define NBIDDERS 6
#define NBIDS 6
struct bidder { int who, most, rating, scam; };          // rating: 1..5, what others say about them
struct auction { uint32_t rng; int top, amount, nbids; struct bidder b[NBIDDERS]; struct { int who, amount; } bid[NBIDS]; };      // top: -1 nobody. bid: the latest first
void auction_people(struct auction *a, const struct person *p, uint32_t seed, int photo);       // photo: one of them helps
int auction_step(struct auction *a);                     // one more bid: who (an index in b), or -1: nobody goes higher
int auction_wait(struct auction *a);                     // seconds until the next
const char *bidder_name(const struct auction *a, int i), *bidder_line(const struct auction *a, int i);
