#include <string.h>
#include "family.h"
static uint32_t roll(struct deal *d, uint32_t n) { uint32_t x = d->rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; d->rng = x; return (x >> 4) % n; }
static int tidy(int v) { v = v / 50 * 50; return v < 50 ? 50 : v; }
void deal_start(struct deal *d, uint32_t seed) {
    static const struct { int from, to, patience; } K[NKINDS] = {{3000, 8000, 5}, {2000, 6000, 5}, {200, 900, 4}, {0, 0, 3}, {4000, 9000, 5}};
    static const uint8_t ODDS[20] = {SCARED, SCARED, SCARED, SCARED, SCARED, CHEAP, CHEAP, CHEAP, CHEAP, POOR, POOR, POOR, COLD, COLD, COLD, COLD, SLY, SLY, SLY, SLY};
    memset(d, 0, sizeof *d); d->rng = seed ? seed : 1; for (int i = 0; i < 4; i++) roll(d, 2);
    d->kind = ODDS[roll(d, 20)]; d->patience = K[d->kind].patience; d->line = "";
    d->worth = K[d->kind].to ? tidy(K[d->kind].from + (int)roll(d, (uint32_t)(K[d->kind].to - K[d->kind].from))) : 0;
    d->trap = d->kind == SLY && roll(d, 5) < 3;
}
int deal_wait(struct deal *d) { return 8 + (int)roll(d, 13); }
void deal_ask(struct deal *d, int amount) { d->asked = amount; d->state = D_WAITING; }
void deal_talk(struct deal *d) { d->talked = 1; d->asked = 0; d->state = D_WAITING; }
void deal_threaten(struct deal *d) { d->threatened = 1; d->asked = -1; d->state = D_WAITING; }
void deal_photo(struct deal *d, int rough) { d->seen = rough ? 2 : 1; d->asked = -2; d->state = D_WAITING; }
static void say(struct deal *d, enum deal_state s, const char *line) { d->state = s; d->line = line; }
void deal_answer(struct deal *d) {
    if (d->state != D_WAITING) return;
    if (d->asked == -2) {
        d->asked = 0;
        if (d->kind == COLD) { say(d, D_TALKING, "Nice lighting. Still no"); return; }
        d->worth = tidy(d->seen == 2 ? d->worth * 2 : d->worth * 3 / 2); d->patience++; say(d, D_TALKING, "What have you done to them?! How much?"); return;
    }
    if (d->asked < 0) {                                 // they were threatened
        d->asked = 0;
        if (d->kind == COLD) { say(d, D_TALKING, "Do what you want. I never liked them"); return; }
        if (d->kind == SLY || !roll(d, 5)) { d->offer = 0; say(d, D_OFF, "That's it. I'm calling the police"); return; }
        d->worth = tidy(d->worth * 13 / 10); d->patience++; say(d, D_TALKING, "No! Please! I'll find more money"); return;
    }
    if (!d->asked) {                                    // they heard them
        d->worth = tidy(d->worth * 5 / 4); if (d->kind == COLD) d->worth = 0; else d->patience++;
        say(d, D_TALKING, d->kind == COLD ? "Sounds fine to me. Keep them" : "Oh god. Don't hurt them. How much?"); return;
    }
    int fair = d->asked <= d->worth, silly = d->worth && d->asked > d->worth * 2;
    d->patience -= silly ? 2 : 1;
    if (d->offer && d->asked <= d->offer) { say(d, D_AGREED, "Deal. Let them go and it's yours"); return; }
    switch (d->kind) {
    case SCARED: if (fair) { say(d, D_AGREED, "Yes! Anything! Just let them go"); return; } break;
    case CHEAP: {
        int next = d->offer ? tidy(d->offer + (d->worth - d->offer) / 2) : tidy(d->worth * 2 / 5);
        if (d->asked <= next || (fair && d->patience <= 1)) { say(d, D_AGREED, "Fine. You're robbing me, you know that?"); return; }
        if (d->patience > 0) { d->offer = next; say(d, D_TALKING, "Are you crazy? This is what I'll pay"); return; }
        break;
    }
    case POOR: if (fair) { say(d, D_AGREED, "It's all we have. Please"); return; } break;
    case COLD: if (d->patience > 0) { say(d, D_TALKING, d->patience > 1 ? "Who? Never heard of them" : "Keep them. I'm hanging up"); return; } break;
    case SLY:
        if (d->stalls < 2 && d->patience > 0) { static const char *const W[2] = {"Sure. I need some time. Where are you?", "The bank is slow. Stay on the line..."}; say(d, D_TALKING, W[d->stalls++]); return; }
        if (fair) { say(d, D_AGREED, "OK, OK. Let them go. You'll get it"); return; }
        break;
    default: break;
    }
    if (d->patience <= 0) { d->offer = 0; say(d, D_OFF, d->kind == COLD ? "They hung up. Nobody will pay for this one" : "They hung up. You asked too much"); return; }
    if (d->worth) d->offer = tidy(d->kind == POOR ? d->worth : d->worth * 7 / 10);
    say(d, D_TALKING, d->kind == POOR ? "We don't have that! This is all there is" : "That's too much! We can get you this");
}
