#include <string.h>
#include "words.h"
enum { ANY, GIRL, BOY, PARTNER, PARENT, SIBLING, GROWN, FOUGHT, SUNDAY, BAGGED };
// $A picks up the phone at home; $B is the one the line is about
static const struct { int when, who; const char *text; } SAY[] = {
    {0, ANY, "I didn't see your face. I swear I didn't."}, {0, ANY, "My hands are going numb."}, {0, ANY, "Is this about money? I don't have much."}, {0, ANY, "You've got the wrong person."}, {0, ANY, "I'm $N. My name is $N."},
    {1, GIRL, "I have to pick up my little girl. She waits by the gate."}, {1, BOY, "My boy can't sleep if I don't say goodnight."}, {1, GIRL, "She still needs someone to do her hair for school."}, {1, BOY, "He has a loose tooth. He wanted me to be there."},
    {1, PARTNER, "$B doesn't know where the papers are. For the house."}, {1, PARTNER, "$B will be holding dinner."}, {1, PARENT, "$B calls me every night. What will $B think?"}, {1, PARENT, "$B can't do the stairs alone."}, {1, SIBLING, "Can I call $B? Just so they don't drive around all night."},
    {1, SIBLING, "$B and I shared a room for twelve years. You learn to breathe quietly."}, {1, GROWN, "$B is driving down this weekend."}, {1, FOUGHT, "Tell $A it was a stupid fight. Tell $A I know that."}, {1, SUNDAY, "They'll have set a place for me. They always do."},
    {1, ANY, "I think I left the stove on."}, {1, ANY, "You can have the wallet. Can I keep the pictures?"}, {1, ANY, "I was only going out for a minute."}, {1, ANY, "Somebody has to feed the dog."},
    {2, BAGGED, "I can't see. Are you still there?"}, {2, ANY, "What time is it?"}, {2, ANY, "Is it dark out?"}, {2, ANY, "I'm cold."}, {2, ANY, "Could you just say something?"},
    {3, ANY, "Please don't."}, {3, ANY, "Okay. Okay. Okay."}};
enum { NSAY = sizeof SAY / sizeof *SAY };
typedef char fits_[NSAY <= 32 ? 1 : -1];                           // (said is a bit for each)
static int kin_with(const struct household *h, int a, int b) { for (int i = 0; i < h->nkin; i++) if (h->kin[i].tie == a || h->kin[i].tie == b) return i; return -1; }
static int about(const struct household *h, int who, int bagged) {      // which of them it's about; -1: it doesn't fit
    switch (who) {
    case GIRL: return h->girl ? 0 : -1; case BOY: return h->boy ? 0 : -1;
    case PARTNER: return kin_with(h, T_PARTNER, T_PARTNER); case PARENT: return kin_with(h, T_MOTHER, T_FATHER); case SIBLING: return kin_with(h, T_BROTHER, T_SISTER); case GROWN: return kin_with(h, T_CHILD, T_CHILD);
    case FOUGHT: return h->fight == 1 ? 0 : -1; case SUNDAY: return h->fight == 6 ? 0 : -1; case BAGGED: return bagged ? 0 : -1;
    default: return 0;
    }
}
int words_next(const struct household *h, int count, uint32_t *said, int rough, int bagged, uint32_t rnd, char *out, size_t n) {
    int can[NSAY], k = 0; if (count >= ENOUGH) return 0;
    for (int when = rough ? 3 : count < 3 ? 0 : count < 8 ? 1 : 2; !k && when < (rough ? 4 : 3); when++) for (int i = 0; i < NSAY; i++) if (SAY[i].when == when && !(*said >> i & 1) && about(h, SAY[i].who, bagged) >= 0) can[k++] = i;
    if (!k) return 0;                              // nothing left to say
    int i = can[(rnd >> 7) % (unsigned)k]; *said |= 1u << i; household_text(h, SAY[i].text, 0, about(h, SAY[i].who, bagged), out, n); return 1;
}
int wallet(const struct household *h, enum paper out[NPAPERS]) {
    static const enum paper ALSO[3] = {P_RECEIPT, P_SHOPPING, P_TICKETS}; int n = 0, skip = (int)(h->seed >> 9) % 3;
    out[n++] = P_LICENCE; for (int i = 0; i < 3; i++) if (i != skip) out[n++] = ALSO[i];
    if (h->bond >= 35) out[n++] = P_STRIP;
    if (h->girl || h->boy) out[n++] = P_DRAWING;
    return n;
}
void paper_text(const struct household *h, enum paper p, char *out, size_t n) {
    int b = kin_with(h, T_PARTNER, T_PARTNER); if (b < 0) b = 0;
    static const char *const T[NPAPERS] = {"The picture was taken on a bad day. $N never got around to a new one.", "From this morning. Two sandwiches, and a birthday card that isn't in the wallet.", "Folded so often that the paper is soft. Nobody carries this around for the money.",
        "It's not $N's handwriting. The last line isn't for the store.", "Three out of four. $B has the other one.", "Two of them, for Saturday. The seats are next to each other."};
    household_text(h, T[p], 0, b, out, n);
}
