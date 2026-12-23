// The game side, on a phone_job worker: the player's money.
#pragma once
#include <stdint.h>
enum { POT_WALLET, POT_BANK, POT_BANK2, POT_STASH, NPOTS };
enum game_code { G_OK, G_NOT_READY, G_WRONG_GAME, G_HOST, G_AWAY,
    G_POOR,            // not enough in the wallet
    G_FULL,            // the wallet can't hold it
    G_EMPTY,           // nothing in it at all: the game has no wallet item to add to then
    G_NOT_FOUND,       // the wallet couldn't be found for certain: nothing was changed
    G_UNDONE,          // the change didn't show, and was taken back
    G_CANCELLED };
#define WALLET_MAX 20000
struct pay_job { enum game_code code; int64_t change, wallet, was, bank; char why[64]; };       // change: below 0 takes. wallet: what's in it now. why: what happened, for the Money page
enum game_code cave_at(uint64_t *at);           // our code in the game: put in when it isn't yet
void *pay_run(void *job);
struct screen_job { int64_t was, bank, now; int found; };      // the amount the game shows; found 1: changed
void *screen_run(void *job);
struct place { float x, y, z, heading; };
struct place_job { enum game_code code; struct place at; };
void *place_read(void *job);
struct way_job { enum game_code code; struct place to; };
void *way_run(void *job);       // the waypoint on the map
struct stars_job { enum game_code code; int stars; };
void *stars_run(void *job);     // the police come, this many stars
struct courier_job { enum game_code code; uint64_t a, b; int sum, look, has; int64_t before, wallet; };
void *courier_run(void *job);   // someone (a, b) carries this much: the player takes it off them, and the game books it. look 1: only read
                                // before: the wallet as it was, -1 unknown. out: the wallet now; has: what the game says they carry, -1 unknown
