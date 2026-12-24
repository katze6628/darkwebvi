#include <string.h>
#include "aftermath.h"
static uint32_t pick(const struct sale *s, uint32_t salt, uint32_t n) { uint32_t x = (s->seed ^ salt * 2654435761u) | 1; for (int i = 0; i < 3; i++) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; } return (x >> 5) % n; }
// $N their first name, $H He/She, $h he/she, $m him/her, $s his/her, $B who has them
static const struct { const char *word, *where, *how; } FATE[] = {
    {"Cartel labour", "$B passed $N on to a cartel. $H works a field from before the sun is up. Nobody there uses names.", "$N has stopped asking when it ends. The ones who ask get moved, and nobody sees them again."},
    {"Forced courier", "$N carries drugs over the border now. They showed $m a photo of $s front door, and that was enough.", "Fourth trip. $N knows the guards' shifts by heart. $H still throws up before every one."},
    {"Punching bag", "$B runs fights in a warehouse. $N isn't one of the fighters. $H is what they warm up on.", "Two ribs, one ear that doesn't hear any more. They patch $m up so that $h can stand again by Friday."},
    {"Fishing boat", "A trawler, far out. $N guts fish for eighteen hours a day. There's no radio, and no shore to swim to.", "The skipper has $s passport in a box with forty others. $N counted them once."},
    {"Scam call center", "A locked floor, two hundred phones. $N calls old people and takes their savings. No quota, no food.", "$N got a woman on the line who sounded like $s mother. $H hung up. That cost $m two days without water."},
    {"Illegal mine", "$N digs in a shaft that isn't on any map. The lamp has to last the week.", "Part of the tunnel came down on Tuesday. They were told to dig around it."},
    {"The swamp", "$B keeps $N in a shed on stilts. There's singing at night. $H has learned the words.", "They call $N by another name now. Some mornings it takes $m a moment to remember the real one."},
    {"The island", "$B gave $N shoes and ten minutes. Then the dogs.", "$N has made it nine days. $H sleeps in trees, an hour at a time."}};
#define NFATES (sizeof FATE / sizeof *FATE)
static const char *const FAMILY[] = {
    "$N has two children. The youngest sets the table for four every night, and won't let anyone take the plate away.",
    "$N's daughter is seven. She sleeps in $s sweater. It's starting to smell of nothing.",
    "$N's son asks every evening if $h is home yet. They've stopped saying 'tomorrow'.",
    "$N's mother keeps the porch light on. She has replaced the bulb three times.",
    "$N's father drives around at night with a stack of flyers. He hasn't been to work since.",
    "The police keep asking what happened at home that night. The neighbors whisper about $N's family. The kids hear it at school.",
    "$N's brother sold his truck to pay a man who said he could find $m. The man is gone too.",
    "Nobody reported $N missing. $S landlord put $s things on the street after three weeks.",
    "$N's family shrugged. 'Always was trouble.' $S name came off the mailbox the same day.",
    "$N's sister calls $s voicemail to hear the voice. Yesterday it said the mailbox was full."};
#define NFAMILY (sizeof FAMILY / sizeof *FAMILY)
static const char *const END[] = {
    "Nothing after that. No body, no grave, no answer. The file was closed for lack of leads.",
    "$N was found in a ditch, by someone walking a dog. The family got a phone call and a plastic bag with $s watch.",
    "$N got out. $H walked for two nights. $H is home, but $h sleeps on the floor with the lights on.",
    "$N is still there. Tomorrow will be the same as today."};
static const char *const SAVED = "Your tip worked. They kicked the door in at dawn, and $N was alive. $H doesn't talk about it. But $h is home.";
static const char *const LATE = "Your tip came too late. The place was empty. There was a line scratched in the wall for every day.";
static const char *const BACK[STAGES] = {
    "$N is home. $H won't let anyone close the bedroom door.", "$N jumps when the phone rings. $H hasn't been outside since.",
    "The family sold the house to pay you. They live with an aunt now. Nobody says it's $s fault. $H says it every day.", "$N went back to work today. $H got as far as the parking lot."};
int stages_by(const struct sale *s, long now) { static const int AT[STAGES] = {1, 5, 12, 25}; long m = (now - s->when) / 60; int n = 0; while (n < STAGES && m >= AT[n]) n++; return n; }
static unsigned fate(const struct sale *s) {            // some buyers can only mean one thing
    static const struct { const char *who; int fate; } SURE[] = {{"SwampCult", 6}, {"IslandHunts", 7}, {"CallCenter9", 4}, {"SumoCircuit", 2}};
    for (unsigned i = 0; i < sizeof SURE / sizeof *SURE; i++) if (!strcmp(s->to, SURE[i].who)) return (unsigned)SURE[i].fate;
    return pick(s, 1, 6);
}
static int late(const struct sale *s) { return pick(s, 4, 100) >= 75; }
int saved(const struct sale *s) { return s->home || (s->told >= STAGES && ((s->tipped && !late(s)) || (!s->tipped && pick(s, 3, 4) == 2))); }
const char *fate_of(const struct sale *s) { return s->home ? "Back home" : !s->told ? "Sold" : s->told >= STAGES && saved(s) ? "Found alive" : FATE[fate(s)].word; }
void story(const struct sale *s, int stage, char *out, size_t n) {
    const char *t = s->home ? BACK[stage] : stage == 0 ? FATE[fate(s)].where : stage == 1 ? FATE[fate(s)].how : stage == 2 ? FAMILY[pick(s, 2, NFAMILY)] : s->tipped ? late(s) ? LATE : SAVED : END[pick(s, 3, 4)];
    size_t k = 0; if (!n) return;
    for (; *t && k + 1 < n; t++) {
        char first[40]; const char *w = NULL;
        if (*t == '$') {
            size_t f = strcspn(s->name, " "); memcpy(first, s->name, f < 39 ? f : 39); first[f < 39 ? f : 39] = 0;
            switch (t[1]) { case 'N': w = first; break; case 'B': w = s->to; break; case 'H': w = s->male ? "He" : "She"; break; case 'h': w = s->male ? "he" : "she"; break; case 'm': w = s->male ? "him" : "her"; break; case 's': w = s->male ? "his" : "her"; break; case 'S': w = s->male ? "His" : "Her"; break; default: break; }
        }
        if (!w) { out[k++] = *t; continue; }
        for (; *w && k + 1 < n; w++) out[k++] = *w;
        t++;
    }
    out[k] = 0;
}
