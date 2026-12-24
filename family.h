// The family on the other end of the phone. Nothing here touches the game.
#pragma once
#include <stdint.h>
enum family_kind { SCARED, CHEAP, POOR, COLD, SLY, NKINDS };
enum deal_state { D_NEW, D_WAITING, D_TALKING, D_AGREED, D_OFF };      // waiting: for their answer. off: they won't talk any more
#define DEAL_SEED(seed) ((seed) ^ 0x9e3779b9u)       // a person's seed -> their family's way of dealing
struct deal { enum family_kind kind; enum deal_state state; int worth, asked, offer, patience, stalls, talked, threatened, seen, trap; uint32_t rng; const char *line; };
void deal_start(struct deal *d, uint32_t seed);
void deal_ask(struct deal *d, int amount);      // -> waiting
void deal_talk(struct deal *d);                 // let them hear the voice: once, it's worth more after
void deal_threaten(struct deal *d);             // once: some give more, some call the police
void deal_photo(struct deal *d, int rough);                // once: a photo of them. It works better than words
void deal_answer(struct deal *d);               // what they say to it: line, and the state after
int deal_wait(struct deal *d);                  // how long they think about it, in seconds
