// Dark Market: knock someone out, put them in a trunk the way the game does it, and sell them: to their family, or
// to the highest bidder. Everyone in it is an adult, and made up.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "phone.h"
#include "app_gen.h"
#include "aftermath.h"
#include "family.h"
#include "force.h"
#include "household.h"
#include "life.h"
#include "market.h"
#include "memory.h"
#include "money.h"
#include "scene.h"
#include "spots.h"
#include "steps.h"
#include "watch.h"
#include "words.h"
#include "papers.h"

enum { PAGE_HOME, PAGE_SUB };
enum { AT_HOME, AT_VICTIM, AT_FAMILY, AT_AUCTION, AT_SCENE, AT_SOLD, AT_STORY, AT_KIN, AT_WALLET, AT_LIFE, AT_HOW, AT_CHECK, NPLACES };
#define ROWS 32
#define SETTLE_S 0.35
#define LOOSE_S 90           // out of the trunk this long, with no deal: they got away
#define PAY_S 15             // after you've left them there, this long until the money is there
#define THERE_M 40.0f        // this close to a place is there
#define LEFT_M 60.0f         // this far from it is gone again
#define TRACE_S 60           // the police need this long to trace a call,
#define TRACE_M 250.0f       // and look this far around where it was made
#define AUCTION_S 75
enum { NOTHING = -1, GO_VICTIM = -2, GO_HOW = -3, GO_CHECK = -4, COLLECT = -5, STOWED = -6, OFFER = -7, TALK = -8, LEFT_IT = -9, DROP = -10, WALLET = -11, GO_FAMILY = -12, GO_AUCTION = -13, GO_SCENE = -14,
    THREATEN = -15, START = -16, ACCEPT = -17, WAY = -18, CANCEL = -19, HIDE = -20, TIE = -21, PUSH = -22, GET_OUT = -23, ALL = -24, POSE = -25, BLOODY = -26, STORM = -27, PHOTO = -28, DIRECT = -29, SCARE = -30, BAG = -31, BAG_UP = -32, BAG_DOWN = -33, BAG_TURN = -34, GO_SOLD = -35, TIP = -36, GO_ROUGH = -37, GO_KIN = -38, GO_WALLET = -39, NEXT = -40, GO_LIFE = -41, YES = -42, NO = -43, TRY = 300, SOLD = 200, ASK = 100 };
static const int PRICE[] = {500, 1000, 2500, 5000, 7500, 10000};
#define NPRICES ((int)(sizeof PRICE / sizeof *PRICE))
static const char *const MEN[] = {"Ray", "Dale", "Hector", "Troy", "Marcus", "Eddie", "Luis", "Wade", "Curtis", "Andre", "Vince", "Omar"}, *const WOMEN[] = {"Tina", "Carla", "Rosa", "Dana", "Brenda", "Yvette", "Marcy", "Lorena", "Sheila", "Gina", "Nadia", "Paula"};
static const char *const LAST[] = {"Mercer", "Pruitt", "Delgado", "Boone", "Vance", "Castillo", "Hobbs", "Ferro", "Lyle", "Santos", "Greer", "Maddox"};

enum where { NOBODY, HELD, TRUNK, LOOSE };
static struct { struct who who; enum where at; float x, y; int rough, male; int sure, misses, was_in, found, dead, inside, tied, scared, bagged, posed, pose, bloody; double loose, answer; char name[40]; const char *kin; uint32_t seed; struct person is; struct deal deal; } g_v;     // the one you have. sure: the player says they're in the trunk
enum job { J_NONE, J_FAMILY, J_PERSON };
static struct { enum job kind; struct place at; int spot, sum, scam, placed; double money; uint32_t seed; char name[40], to[24]; } g_d;      // what goes where, for how much
static struct auction g_a; static int g_a_on; static double g_a_next, g_a_end;
static struct { int on, stars; struct place at; double until; } g_t;                 // the police, tracing a call
static struct { int set; struct place at; } g_hide;
static struct scene_job g_scene; static int g_scening, g_storm, g_next[4], g_nnext;             // what the scene still has to do
static struct force_job g_force; static int g_forcing, g_bagging, g_scare, g_quiet, g_come, g_high, g_turn; static double g_scare_at, g_scare_end, g_hold; static struct who g_car;      // scare: waiting for a gun to be aimed. come: the buyer is due once the phone is out
static struct { int on, looked, found, sum; struct place at; int spot; } g_c;      // your money, in a bag somewhere. found: a bag you can see
#define SALES 28
static struct sale g_sale[SALES]; static int g_nsales, g_one; static double g_news;       // who went where, the latest first
static struct household g_h, g_home[SALES], g_was_h; static int g_nhomes, g_dirty, g_was;       // their families: of the one you have; of the others; and from before the app started
static uint32_t g_kin_of, g_said; static int g_words, g_sweaty, g_due, g_thing, g_shows = -1, g_wants = -1; static double g_talk, g_eyes; static char g_last[128];       // what they've said to you so far
static struct life_job g_life; static int g_living, g_tried = -1, g_can[NLIVES], g_mode[NLIVES];       // g_can: 0 not tried, 1 yes, 2 no, 3 the game doesn't do it
static const char *const LIFE[NLIVES] = {"They look at you", "They make a sound", "They sweat"}, *const LIFE_KEY[NLIVES] = {"life_look", "life_voice", "life_sweat"};
static char g_was_case[EXTRA], g_case[EXTRA]; static double g_kept, g_since;
static int g_carry; static double g_carry_end;
static struct who g_foe; static int g_foe_ok, g_foe_male;       // the last person they hit
static struct watch_job g_watch; static struct place_job g_me; static int g_watching, g_known; static double g_look;
static struct way_job g_way; static struct stars_job g_stars; static int g_waying;
static struct screen_job g_screen; static int g_screen_id;
static struct pay_job g_pay; static int g_busy, g_paying; static int64_t g_wallet = -1;
static int g_waiting, g_paid, g_total;                          // money to collect; deals paid, and what they brought
static int g_seen;
static int g_what[ROWS], g_rows, g_shown, g_focus, g_at, g_row_at[NPLACES], g_sure; static double g_settle, g_opened;

static void status(const char *s) { char b[128]; snprintf(b, sizeof b, "> %s", s); phone_text(TXT_STATUS, b); }
static void title(const char *what, const char *name) {          // a prompt: root@d4rk:~$ open rosa_delgado
    char b[128]; int n = snprintf(b, sizeof b, "root@d4rk:~$ %s%s", what, name && what[strlen(what) - 1] != '/' ? " " : ""), k = n;
    if (name) { snprintf(b + n, sizeof b - (size_t)n, "%s", name); for (; b[k]; k++) b[k] = b[k] == ' ' ? '_' : b[k] >= 'A' && b[k] <= 'Z' ? (char)(b[k] + 32) : b[k]; }
    phone_text(TXT_TITLE, b);
}
static void draw(void);
static char *cash(int64_t v) {          // $1,234 (a few at a time)
    static char out[4][32]; static int turn; char d[32], *o = out[turn = (turn + 1) & 3]; int k = 0, len = snprintf(d, sizeof d, "%lld", (long long)v);
    o[k++] = '$';
    for (int i = 0; i < len && k < 29; i++) { if (i && (len - i) % 3 == 0) o[k++] = ','; o[k++] = d[i]; }
    o[k] = 0; return o;
}

static float dist(const struct place *p) { return g_known ? hypotf(p->x - g_me.at.x, p->y - g_me.at.y) : -1; }
static int near_it(const struct place *p, float m) { float d = dist(p); return d < 0 || d < m; }        // (nobody knows where you are: take your word for it)
static const char *way(const struct place *p) {
    static char out[2][32]; static int turn; static const char *const W[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"}; char *o = out[turn ^= 1]; float d = dist(p); const char *w;
    if (d < 0) return " ";
    if (d < THERE_M) return "You're here";
    w = W[(int)lroundf(atan2f(p->x - g_me.at.x, p->y - g_me.at.y) / 0.78539816f) & 7];
    if (d < 1000) snprintf(o, 32, "%.0f m %s", d, w); else snprintf(o, 32, "%.1f km %s", d / 1000, w);
    return o;
}

// ---- ransom.txt: only what's yours. The person themselves is gone with the game ----
static void path(char *p, size_t n, const char *name) { snprintf(p, n, "%s/%s", phone_dir(), name); }
static void save(void) {
    char a[256], b[256]; path(a, sizeof a, "ransom.txt.new"); path(b, sizeof b, "ransom.txt");
    FILE *f = fopen(a, "w"); if (!f) return;
    fprintf(f, "ransom2 %d %d %d %d\nshop %d %.2f %.2f %.2f\n", g_waiting, g_paid, g_total, g_seen, g_hide.set, g_hide.at.x, g_hide.at.y, g_hide.at.z);
    int bad = ferror(f) | fflush(f) | fsync(fileno(f)); bad |= fclose(f);
    if (bad || rename(a, b)) { remove(a); status("Couldn't save that"); }
}
static void load(void) {
    char p[256]; int v, w, n, t, q; path(p, sizeof p, "ransom.txt"); FILE *f = fopen(p, "r"); if (!f) return;
    if (fscanf(f, "ransom%d %d %d %d %d", &v, &w, &n, &t, &q) == 5 && w >= 0 && n >= 0 && t >= 0) {
        g_waiting = w; g_paid = n; g_total = t; g_seen = q;
        if (v >= 2 && fscanf(f, " shop %d %f %f %f", &g_hide.set, &g_hide.at.x, &g_hide.at.y, &g_hide.at.z) != 4) g_hide.set = 0;
    }
    fclose(f);
}

// ---- sold.txt: who went where ----
static void sales_save(void) {
    char a[256], b[256]; path(a, sizeof a, "sold.txt.new"); path(b, sizeof b, "sold.txt"); FILE *f = fopen(a, "w"); if (!f) return;
    for (int i = 0; i < g_nsales; i++) { struct sale *s = &g_sale[i]; fprintf(f, "sold1\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%ld\t%s\t%s\n", s->seed, s->age, s->male, s->sum, s->home, s->told, s->tipped, s->seen, s->when, s->to, s->name); }
    int bad = ferror(f) | fflush(f) | fsync(fileno(f)); bad |= fclose(f);
    if (bad || rename(a, b)) remove(a);
}
static void sales_load(void) {
    char p[256], line[256]; path(p, sizeof p, "sold.txt"); FILE *f = fopen(p, "r"); if (!f) return;
    while (g_nsales < SALES && fgets(line, sizeof line, f)) {
        struct sale s = {0};
        if (sscanf(line, "sold1\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%ld\t%23[^\t]\t%39[^\n]", &s.seed, &s.age, &s.male, &s.sum, &s.home, &s.told, &s.tipped, &s.seen, &s.when, s.to, s.name) == 11 && s.told >= 0 && s.told <= STAGES) g_sale[g_nsales++] = s;
    }
    fclose(f);
}

// ---- the list ----
static void row(int what, const char *name, const char *value) { if (g_rows < ROWS) { g_what[g_rows] = what; phone_list_row(0, g_rows++, 0, name, value); } }
static void line(const char *text) { if (g_rows < ROWS) { g_what[g_rows] = NOTHING; phone_list_row(0, g_rows++, 2, text, " "); } }       // one line, small
static void picture(enum paper p, const char *a, const char *b) { if (g_rows < ROWS) { g_what[g_rows] = NOTHING; phone_list_row(0, g_rows++, 3, a, b); if (g_wants != (int)p) { g_wants = (int)p; g_shows = -1; } } }
static void picture_tick(double now) { static double next; if (g_at != AT_WALLET || g_shows == g_wants || g_wants < 0 || now < next || phone_shown() != 1) return; next = now + 0.6; if (!phone_picture(PIC_PAPER, PAPER[g_wants], sizeof PAPER[g_wants])) g_shows = g_wants; }
static void tall(const char *text) { if (g_rows < ROWS) { g_what[g_rows] = NOTHING; phone_list_row(0, g_rows++, 1, text, " "); } }       // a few lines of text
static void show(int focus) {
    if (focus >= g_rows) focus = g_rows - 1;
    for (int i = g_rows; i < ROWS; i++) { g_what[i] = NOTHING; if (i < g_shown) phone_list_row(0, i, 0, " ", " "); }
    if (g_rows > g_shown) phone_list_count(0, g_shown = g_rows);
    g_focus = focus; phone_list_focus(0, focus); g_settle = phone_now() + SETTLE_S;
}
static void go(int at) { g_at = at; g_opened = phone_now(); g_sure = 0; draw(); show(g_row_at[at]); if (at != AT_HOME) phone_page(PAGE_SUB); }
static void enter(int at) { g_row_at[at] = 0; go(at); }
static void redraw(void) { int n = g_rows; draw(); if (g_rows != n) show(g_focus); }
static const char *place(void) { return g_v.at == TRUNK ? g_v.dead ? "Dead, in your trunk" : g_v.tied ? "Tied up, in your car" : "In your trunk" : g_v.at == HELD ? g_v.dead ? "Dead, over your shoulder" : "Over your shoulder" : g_v.at == LOOSE ? g_v.dead ? "Dead, on the ground" : g_v.tied ? g_v.bagged ? "Tied up, bag on" : "Tied up" : g_v.scared ? "Hands up" : g_v.posed ? "Where you put them" : "Not in your trunk" : " "; }
static const char *answer(int v) { return v == 2 ? "A person" : v == 1 ? "Yes" : v == 0 ? "No" : v == -2 ? "Other code" : "-"; }
static int left(double until) { double s = until - phone_now(); return s < 0 ? 0 : (int)s + 1; }
static int yours(void) { return g_v.at && !g_v.dead && (g_v.at == TRUNK || (g_v.at == LOOSE && (g_v.tied || g_v.scared || g_v.posed))); }       // they won't walk off while you do business
static void the_job(void) {                     // the rows of what's to be brought
    char a[96];
    row(NOTHING, "Drop point", g_d.placed ? "Now walk away" : SPOT_NAME[SPOTS[g_d.spot].kind]); row(WAY, "Show the way", way(&g_d.at));
    snprintf(a, sizeof a, "%s, %s", g_d.to, cash(g_d.sum)); row(NOTHING, "Paid by", a);
    if (!g_d.placed && g_v.at == TRUNK && g_v.tied) row(GET_OUT, g_forcing && !g_quiet ? "One moment..." : "Get them out", " ");
    if (!g_d.placed) row(LEFT_IT, "I left them here", dist(&g_d.at) >= THERE_M ? "Go there first" : " ");
    if (!g_d.money) row(CANCEL, g_sure == CANCEL ? "Press again to cancel" : "Cancel the deal", " ");
}
static struct household *family_of(uint32_t seed) { if (g_v.at && seed == g_v.seed) return &g_h; for (int i = 0; i < g_nhomes; i++) if (g_home[i].seed == seed) return &g_home[i]; return NULL; }
static void bids(void) {
    char a[96];
    row(NOTHING, "Highest bid", g_a.top < 0 ? "Nobody yet" : cash(g_a.amount));
    if (g_a.top >= 0) { snprintf(a, sizeof a, "Sell to %s", bidder_name(&g_a, g_a.top)); char b[32]; snprintf(b, sizeof b, "Rated %d/5", g_a.b[g_a.top].rating); row(ACCEPT, a, b); }
    snprintf(a, sizeof a, "%d s", left(g_a_end)); row(NOTHING, "Closes in", g_a_next ? a : "Closed");
    for (int i = 0; i < g_a.nbids; i++) row(NOTHING, bidder_name(&g_a, g_a.bid[i].who), cash(g_a.bid[i].amount));
}
static void draw(void) {
    char a[96]; struct deal *d = &g_v.deal; struct person *p = &g_v.is;
    g_rows = 0;
    switch (g_at) {
    case AT_HOME:
        title("ls", NULL);
        if (g_v.at) row(GO_VICTIM, g_v.name, place());
        else { row(NOTHING, "Nobody in your trunk", " "); row(SCARE, "Hold someone up", g_scare ? "Aim a gun at them" : " "); row(TIE, g_forcing && !g_quiet ? "Tying them up..." : "Tie up who's next to me", " "); if (g_foe_ok) row(STOWED, "The one I hit is in my trunk", " "); }
        if (g_t.on) { float m = dist(&g_t.at); if (m < 0 || m >= TRACE_M) snprintf(a, sizeof a, "%d s, you're clear", left(g_t.until)); else snprintf(a, sizeof a, "%d s, get %.0f m further", left(g_t.until), TRACE_M - m); row(NOTHING, "Police trace", a); }
        if (g_d.kind && !g_v.at) row(NOTHING, g_d.name, g_d.money ? "Waiting for the money" : way(&g_d.at));
        if (g_waiting) {
            row(COLLECT, g_c.on ? g_c.found ? "The bag with your money" : "Pick up your money" : "Collect the money", g_c.on ? way(&g_c.at) : cash(g_waiting));
            row(DIRECT, "Or straight to my wallet", cash(g_waiting));
        }
        if (g_nsales) { int fresh = 0; for (int i = 0; i < g_nsales; i++) fresh += g_sale[i].told > g_sale[i].seen; snprintf(a, sizeof a, fresh ? "%d, news of %d" : "%d", g_nsales, fresh); row(GO_SOLD, "What became of them", a); }
        row(HIDE, g_sure == HIDE ? "Press again to move it here" : "My hideout", g_hide.set ? way(&g_hide.at) : "Mark this place");
        row(WALLET, "My wallet", g_wallet >= 0 ? cash(g_wallet) : " ");
        row(GO_HOW, "How it works", " "); row(GO_CHECK, "What the game says", " ");
        break;
    case AT_VICTIM:
        if (!g_v.at) { title("open", "nobody"); row(NOTHING, "Nobody in your trunk", " "); return; }
        title("open", g_v.name); row(NOTHING, "Where", place());
        if (g_d.kind == J_FAMILY || g_d.kind == J_PERSON) { the_job(); snprintf(a, sizeof a, "%d people", g_h.nkin); row(GO_KIN, "Who is missing them", a); row(GO_WALLET, "Their wallet", " "); if (!g_v.dead && *g_last) tall(g_last); break; }
        if (!g_v.dead) {
            if (g_v.at == LOOSE) row(g_v.tied ? PUSH : TIE, g_forcing && !g_quiet ? "One moment..." : g_v.tied ? "Force them into my car" : "Tie them up", " ");
            if (g_v.at == TRUNK && g_v.tied) row(GET_OUT, g_forcing && !g_quiet ? "One moment..." : "Get them out", " ");
            if (g_v.at == LOOSE) row(GO_SCENE, "Set the scene", g_v.posed ? POSES[g_v.pose] : " ");
            if (!yours()) row(STOWED, "They're in my trunk", " ");
            snprintf(a, sizeof a, "%s, %s", g_h.kin[0].name, g_v.kin); row(GO_FAMILY, "Call the family", d->state == D_OFF ? "They hung up" : a);
            row(GO_AUCTION, "Sell at auction", g_a_on ? g_a.top < 0 ? "No bids yet" : cash(g_a.amount) : " ");
        }
        if (!g_v.found) { snprintf(a, sizeof a, "%d people", g_h.nkin); row(GO_KIN, "Who is missing them", a); }
        if (!g_v.found) row(GO_WALLET, "Their wallet", " ");
        if (!g_v.dead && *g_last) tall(g_last);
        if (!g_v.dead && g_v.at == LOOSE && g_v.tied) { int on = 0; for (int i = 0; i < NLIVES; i++) on += g_can[i] == 1; snprintf(a, sizeof a, on ? "%d on" : "Try it", on); row(GO_LIFE, "Make them real", a); }
        row(DROP, g_sure == DROP ? "Press again to forget them" : "Call it off", " ");
        break;
    case AT_FAMILY:
        if (!g_v.at) { title("call", "nobody"); row(NOTHING, "Nobody in your trunk", " "); return; }
        title("call", g_h.kin[0].name); row(NOTHING, g_v.name, place());
        if (d->state == D_WAITING) row(NOTHING, d->asked > 0 ? "You asked" : d->asked ? "You threatened" : "They're listening", d->asked > 0 ? cash(d->asked) : "...");
        else if (d->state == D_OFF) row(NOTHING, "They hung up", " ");
        else if (d->state != D_AGREED) {
            if (d->offer) row(OFFER, "Take their offer", cash(d->offer));
            for (int i = 0; i < NPRICES; i++) { snprintf(a, sizeof a, "Ask %s", cash(PRICE[i])); row(ASK + i, a, d->asked == PRICE[i] ? "They said no" : " "); }
            if (!d->seen) row(PHOTO, "Send a photo", g_v.posed ? " " : "Set the scene first");
            if (!d->talked) row(TALK, "Let the family hear them", " ");
            if (!d->threatened) row(THREATEN, "Threaten them", "They may call the police");
        }
        break;
    case AT_AUCTION: {
        title("auction", g_v.at ? g_v.name : "nobody");
        if (!g_v.at) { row(NOTHING, "Nobody to sell", " "); return; }
        if (g_a_on) bids(); else row(START, "Put them up for auction", g_v.posed ? "With a photo" : "No photo");
        snprintf(a, sizeof a, "%d", p->age); row(NOTHING, "Age", a); snprintf(a, sizeof a, "%d kg", p->kg); row(NOTHING, "Weight", a); snprintf(a, sizeof a, "%d cm", p->cm); row(NOTHING, "Height", a);
        row(NOTHING, "Eyes", EYES[p->eyes]); row(NOTHING, "Shape", SHAPE[p->shape]); row(NOTHING, "Blood", BLOOD[p->blood]); row(NOTHING, "Job", JOB[p->job]);
        break;
    }
    case AT_SCENE:
        title("scene", g_v.at ? g_v.name : "nobody");
        if (g_v.at != LOOSE || g_v.dead) row(NOTHING, "Put them on the ground first", " ");
        else {
            row(ALL, g_scening || g_nnext ? "One moment..." : "Do it all", "Pose, blood, storm"); row(POSE, "Pose", g_v.posed ? POSES[g_v.pose] : "None");
            row(GO_ROUGH, "Rough them up", g_v.rough ? "Done" : "For the photo");
            row(BAG, g_v.bagged ? "Take the bag off" : "Bag over their head", g_v.bagged ? " " : "Needs one nearby");
            if (g_v.bagged) { row(BAG_UP, "Bag higher", " "); row(BAG_DOWN, "Bag lower", " "); row(BAG_TURN, "Turn the bag", " "); }
            row(BLOODY, "Blood on the floor", g_v.bloody ? "More" : " ");
        }
        row(STORM, "Midnight and thunder", g_storm ? "On" : "Off");
        break;
    case AT_SOLD:
        title("cat sold.log", NULL);
        for (int i = 0; i < g_nsales; i++) { struct sale *q = &g_sale[i]; snprintf(a, sizeof a, "%s%s", fate_of(q), q->told > q->seen ? " *" : ""); row(SOLD + i, q->name, a); }
        break;
    case AT_STORY: {
        struct sale *q = &g_sale[g_one]; char t[256];
        title("cat", q->name); snprintf(a, sizeof a, "%d, %s", q->age, q->male ? "man" : "woman"); row(NOTHING, q->name, a);
        if (q->home < B_FREE) row(NOTHING, q->home ? "Ransom paid" : q->to, cash(q->sum));
        if (!q->told) tall("No news yet. It takes a while before anything comes back.");
        for (int i = 0; i < q->told; i++) { story(q, i, t, sizeof t); tall(t); }
        if (!q->home && q->told < STAGES) row(TIP, q->tipped ? "You tipped off the police" : g_sure == TIP ? "Press again: they'll trace you" : "Tip off the police", q->tipped ? "Too soon to tell" : " ");
        { const struct household *h = family_of(q->seed); if (h) { snprintf(a, sizeof a, "%d people", h->nkin); row(GO_KIN, "Who they left behind", a); row(GO_WALLET, "Their wallet", " "); } }
        break;
    }
    case AT_KIN: {
        const struct household *h = family_of(g_kin_of); char t[256]; if (!h) { title("cat", "nobody"); row(NOTHING, "Nothing here", " "); return; }
        title("cat family/", h->name);
        for (int i = 0; i < h->nkin; i++) { snprintf(a, sizeof a, "%s, %s", h->kin[i].name, tie_word(h, i)); row(NOTHING, a, kin_now(h, i)); }
        for (int i = 0; i < ABOUT; i++) { household_about(h, i, t, sizeof t); tall(t); }
        for (int i = h->nmoments > ROWS - g_rows ? h->nmoments - (ROWS - g_rows) : 0; i < h->nmoments; i++) { moment_text(h, &h->moment[i], t, sizeof t); line(t); }
        break;
    }
    case AT_WALLET: {
        const struct household *h = family_of(g_kin_of); enum paper p[NPAPERS]; char t[256]; if (!h) { title("cat", "nobody"); row(NOTHING, "Nothing here", " "); return; }
        int n = wallet(h, p); g_thing %= n; title("open wallet/", h->name);
        if (p[g_thing] == P_LICENCE) { time_t w = (time_t)h->taken; struct tm *y = localtime(&w); snprintf(a, sizeof a, "%d", (y ? y->tm_year + 1900 : 2026) - h->age); picture(P_LICENCE, h->name, a); } else picture(p[g_thing], " ", " ");
        paper_text(h, p[g_thing], t, sizeof t); tall(t); snprintf(a, sizeof a, "%d of %d", g_thing + 1, n); row(NEXT, "The next thing", a);
        break;
    }
    case AT_LIFE:
        title("make", "them_real");
        for (int i = 0; i < NLIVES; i++) row(TRY + i, LIFE[i], g_living && g_tried == i ? "Trying..." : g_can[i] == 1 ? "On" : g_can[i] == 2 ? "Off" : g_can[i] == 3 ? "Didn't work" : "Try it");
        if (g_tried >= 0 && !g_living) { row(YES, g_tried == L_VOICE ? "Yes, I heard it" : "Yes, I saw it", "Keep it on"); row(NO, "No, nothing", "Leave it off"); }
        tall("Stand next to them. Nothing goes on until you've seen it yourself.");
        break;
    case AT_HOW:
        title("cat readme.txt", NULL);
        row(NOTHING, "1. Knock out, or hold up", "With a gun"); row(NOTHING, "2. Put them in a trunk", " "); row(NOTHING, "3. Call the family, or sell them", "On their page");
        row(NOTHING, "4. Leave them at the drop point", "Then walk away"); row(NOTHING, "Low rating?", "They may never pay"); row(NOTHING, "Family hangs up?", "Run: 60 s, 250 m");
        row(NOTHING, "Better price?", "Set the scene, send a photo"); row(NOTHING, "Your money", "In a bag, on your map");
        break;
    case AT_CHECK: {
        static const char *const Q[NSAW] = {"Carrying something", "Hitting someone", "They're there", "Dead", "In or on a car", "Carried by you", "Knocked out"};
        title("debug", NULL);
        { const char *what, *said; for (int i = 0; step_at(i, &what, &said); i++) row(NOTHING, what, said); }
        for (int i = 0; i < NSAW; i++) row(NOTHING, Q[i], answer(g_watch.saw[i]));
        break;
    }
    }
}

static int explain(enum game_code c) {       // 1: fine
    switch (c) {
    case G_OK: return 1;
    case G_NOT_READY: status("Load into story mode first"); break;
    case G_WRONG_GAME: status("This needs GTA VI 01.002.001"); break;
    case G_HOST: status("Update FruitBasket, then restart the game"); break;
    case G_AWAY: status("Keep the phone out until it's done"); break;
    case G_FULL: status("Your wallet can't hold that: $20,000 at most"); break;
    case G_POOR: case G_EMPTY: status("Put some cash in your wallet first"); break;
    case G_NOT_FOUND: status("Couldn't find your wallet for sure. Try again"); break;
    case G_UNDONE: status("That didn't work, so it was undone"); break;
    case G_CANCELLED: status("Cancelled"); break;
    }
    return 0;
}
static void news(const char *s) { status(s); if (phone_shown() != 1) phone_toast("d4rk_m4rket", s); }

// ---- the drop ----
static void way_done(void *r, int st, void *a) { (void)r; (void)a; g_waying = 0; if (st == PHONE_JOB_DONE && g_way.code == G_OK && phone_shown() == 1) status("It's on your map"); }
static void show_way(const struct place *p) { if (g_waying) return; g_way = (struct way_job){.to = *p, .code = G_CANCELLED}; g_waying = phone_job(way_run, &g_way, way_done) > 0; }
static int pick_spot(uint32_t h) {                       // not too far, not next door
    int near[NSPOTS], n = 0, best = 0; float bd = 1e9f;
    for (int i = 0; i < NSPOTS; i++) {
        struct place p = {SPOTS[i].x, SPOTS[i].y, SPOTS[i].z, 0}; float d = dist(&p), off = fabsf(d - 1200);
        if (d > 400 && d < 2500) near[n++] = i;
        if (off < bd) { bd = off; best = i; }
    }
    return n ? near[(h >> 8) % (uint32_t)n] : best;
}
static void drop_start(enum job kind, int sum, int scam, const char *to, const char *name) {
    int spot = pick_spot((uint32_t)sum * 2654435761u + (uint32_t)g_seen * 97u + (uint32_t)g_paid * 7919u);
    memset(&g_d, 0, sizeof g_d); g_d.kind = kind; g_d.seed = g_v.seed; g_d.sum = sum; g_d.scam = scam; g_d.spot = spot;
    g_d.at = (struct place){SPOTS[g_d.spot].x, SPOTS[g_d.spot].y, SPOTS[g_d.spot].z, 0};
    snprintf(g_d.to, sizeof g_d.to, "%s", to); snprintf(g_d.name, sizeof g_d.name, "%s", name); show_way(&g_d.at);
}
static void force(enum force_op op);
static void cash_start(void);
static void pay(int sum);
static void note(uint32_t seed, enum what what, int sum) { struct household *h = family_of(seed); if (h) { remember(h, what, sum, (long)time(NULL)); g_dirty = 1; if (g_at == AT_KIN && phone_shown() == 1) redraw(); } }
static void over(enum back how) {                        // they're gone: from here on it's a story
    if (!g_v.at) return;
    static const enum what W[] = {M_SOLD, M_HOME, M_FREE, M_DEAD};
    if (g_v.found || (how >= B_FREE && g_h.nmoments < 2 && !g_v.tied && !g_v.rough && phone_now() - g_since < 120)) return;       // nobody even noticed
    if (g_h.outcome == O_OPEN) remember(&g_h, W[how], 0, (long)time(NULL));
    if (g_nhomes == SALES) g_nhomes--;
    memmove(g_home + 1, g_home, (size_t)g_nhomes * sizeof *g_home); g_home[0] = g_h; g_nhomes++; g_dirty = 1;
    struct sale s = {.seed = g_v.seed, .age = g_v.is.age, .male = g_v.male, .sum = how < B_FREE ? g_d.sum : 0, .home = (int)how, .when = (long)time(NULL)};
    snprintf(s.name, sizeof s.name, "%s", g_v.name); snprintf(s.to, sizeof s.to, "%s", how < B_FREE ? g_d.to : "Nobody");
    if (g_nsales == SALES) g_nsales--;
    memmove(g_sale + 1, g_sale, (size_t)g_nsales * sizeof *g_sale); g_sale[0] = s; g_nsales++; if (g_at == AT_STORY) g_one++; sales_save();
}
static void placed(void) { if (g_d.placed) return; g_d.placed = 1; g_come = 1; news("Drop point. Open this app, and they'll come"); }

// ---- the police: only when a family won't pay. They trace the call, and look around where it was made ----
static void trace(const struct place *p, int stars) { if (g_t.on || !g_known) return; g_t.on = 1; g_t.at = *p; g_t.stars = stars; g_t.until = phone_now() + TRACE_S; news("They called the police! Get away from here"); }
static void police_done(void *r, int st, void *a) { (void)r; (void)a; if (st == PHONE_JOB_DONE && g_stars.code != G_OK) phone_log("the police didn't come (%d)", g_stars.code); }
static void police_tick(double now) {
    if (!g_t.on || now < g_t.until) return;
    float d = dist(&g_t.at); g_t.on = 0;
    if (d >= 0 && d < TRACE_M) { g_stars = (struct stars_job){.stars = g_t.stars, .code = G_CANCELLED}; phone_job(stars_run, &g_stars, police_done); news("Trace complete. The police found you"); }
    else news("The police searched the area. You were gone");
    if (g_at == AT_HOME) redraw();
}

// ---- the person ----
static void forget(void) { memset(&g_v, 0, sizeof g_v); g_foe_ok = 0; g_a_on = 0; if (g_at == AT_VICTIM || g_at == AT_FAMILY || g_at == AT_AUCTION || g_at == AT_SCENE || g_at == AT_HOME || g_at == AT_LIFE) redraw(); }
static void no_deal(void) { if (g_d.kind == J_FAMILY || g_d.kind == J_PERSON) memset(&g_d, 0, sizeof g_d); }
static void quiet(void) { g_said = 0; g_words = g_sweaty = g_due = 0; g_last[0] = 0; g_talk = g_eyes = 0; }
static void person(uint32_t h, int male) {               // everything about them follows from this one number
    memset(&g_v, 0, sizeof g_v); g_v.seed = h; g_v.male = male;
    snprintf(g_v.name, sizeof g_v.name, "%s %s", (male ? MEN : WOMEN)[h % 12], LAST[(h >> 8) % 12]);
    deal_start(&g_v.deal, DEAL_SEED(h)); person_make(&g_v.is, h ^ 0x51ed270bu, male);
}
static void taken(struct who w, int male) {
    uint32_t h = (uint32_t)(w.a ^ w.a >> 32 ^ w.b * 31 ^ w.b >> 32) * 2654435761u + (uint32_t)++g_seen * 40503u;
    person(h ? h : 1, male); quiet(); g_v.who = w; g_foe_ok = 0; g_a_on = 0; g_since = phone_now();
    household_make(&g_h, g_v.seed, g_v.name, g_v.is.age, male, (int)g_v.deal.kind, family_needs(g_v.seed, g_v.is.age), -1); remember(&g_h, M_TAKEN, 0, (long)time(NULL)); g_v.kin = tie_word(&g_h, 0);
}
static void got(struct who w, int male, int dead) {
    char b[96]; taken(w, male); g_v.at = HELD; g_v.dead = g_v.found = dead;
    snprintf(b, sizeof b, dead ? "%s is dead. Nobody pays for that" : "You've got %s. Now a trunk", g_v.name); news(b);
}
static void job_tick(double now) {                                   // where you are, against where it has to be
    if (!g_d.kind) return;
    float d = dist(&g_d.at);
    if (g_d.money && now >= g_d.money) {
        char b[96]; struct place p = g_d.at; enum job kind = g_d.kind; int scam = g_d.scam, sum = g_d.sum; uint32_t seed = g_d.seed;
        if (kind == J_FAMILY && scam) snprintf(b, sizeof b, "The %s tricked you. No money is coming", g_d.to);
        else if (scam) snprintf(b, sizeof b, "%s is offline. You've been scammed", g_d.to);
        else { g_waiting += sum; g_paid++; g_total += sum; snprintf(b, sizeof b, "%s paid %s. Pick up the bag", g_d.to, cash(sum)); }
        if (kind == J_FAMILY) { note(seed, scam ? M_TRICK : M_PAID, sum); if (scam) note(seed, M_POLICE, 0); }
        memset(&g_d, 0, sizeof g_d); save(); news(b); if (!scam) cash_start(); if (kind == J_FAMILY && scam) trace(&p, 3);
        if (g_at == AT_HOME || g_at == AT_VICTIM) redraw();
        return;
    }
    if (g_d.money || !g_d.placed || g_forcing || (d >= 0 && d < LEFT_M)) return;
    g_d.money = now + PAY_S; news("Good. Now wait for the money");
    over(g_d.kind == J_FAMILY ? B_PAID : B_SOLD); forget();
}
static void watched(void *r, int st, void *a) {
    (void)r; (void)a; g_watching = 0; double now = phone_now(); char b[96]; struct watch_job *w = &g_watch; enum where was = g_v.at; int put = g_d.placed;
    if (st != PHONE_JOB_DONE) return;
    if (g_me.code == G_OK) g_known = 1;
    if (w->code == G_OK && !g_v.inside && (w->car.a || w->car.b)) g_car = w->car;
    if (w->code != G_OK) goto out;
    int about = g_v.at && w->victim.a == g_v.who.a && w->victim.b == g_v.who.b;       // (it can have changed while it looked)
    if (!g_v.at) {
        if (w->hands.a || w->hands.b) got(w->hands, w->male != 0, w->dead == 1);
        else if ((w->foe.a || w->foe.b) && (!g_foe_ok || w->foe.a != g_foe.a || w->foe.b != g_foe.b)) { g_foe = w->foe; g_foe_ok = 1; if (g_at == AT_HOME) redraw(); }
        else if (g_foe_ok && w->victim.a == g_foe.a && w->victim.b == g_foe.b) {
            g_foe_male = w->male != 0;
            if (w->there != 1) { g_foe_ok = 0; if (g_at == AT_HOME) redraw(); }
            else if (w->held == 1) got(g_foe, g_foe_male, w->dead == 1);
        }
    } else if (about) {
        if (w->there == 0) { if (++g_v.misses >= 3 && !g_d.placed) { snprintf(b, sizeof b, "%s is gone. No money", g_v.name); news(b); over(g_v.dead ? B_DEAD : B_FREE); no_deal(); forget(); } goto out; }
        g_v.misses = 0;
        if (w->dead == 1 && !g_v.dead) {
            g_v.dead = 1; g_v.answer = 0; g_a_on = 0; note(g_v.seed, M_DEAD, 0);
            no_deal(); snprintf(b, sizeof b, "%s is dead. Nobody pays for that", g_v.name); news(b); if (g_at == AT_FAMILY || g_at == AT_AUCTION) go(AT_VICTIM); else redraw();
        }
        if (w->held == 1) { g_v.inside = 0; g_v.at = HELD; g_v.sure = 0; g_v.posed = 0; if (!g_forcing) g_d.placed = 0; }
        else if (w->in_car == 1) { g_v.at = TRUNK; g_v.was_in = 1; g_v.sure = 0; g_v.posed = 0; if (!g_forcing) g_d.placed = 0; }
        else if (g_v.inside && g_v.at == TRUNK) {}                 // (they got out: they're put back in)
        else if (!g_v.sure) g_v.at = LOOSE;
        if (g_v.at == TRUNK && was != TRUNK && !g_v.dead && !g_d.kind && g_v.deal.state == D_NEW) { snprintf(b, sizeof b, "%s is in the trunk. Sell them", g_v.name); news(b); }
        if (g_v.at != LOOSE) g_v.loose = 0;
        else if (!g_v.loose) g_v.loose = now;
        if (g_v.at == LOOSE && !g_v.dead) {
            if ((g_d.kind == J_FAMILY || g_d.kind == J_PERSON) && dist(&g_d.at) >= 0 && dist(&g_d.at) < THERE_M) placed();
            else if (!g_d.placed && !g_v.tied && !g_v.scared && !g_v.posed && now - g_v.loose > LOOSE_S) { snprintf(b, sizeof b, "%s got away", g_v.name); news(b); over(g_v.dead ? B_DEAD : B_FREE); no_deal(); forget(); }
        }
    }
out:
    job_tick(now);
    if (g_at == AT_CHECK || g_v.at != was || g_d.placed != put || (phone_shown() == 1 && !g_settle && ((g_at == AT_HOME && (g_t.on || g_d.kind || g_c.on)) || g_at == AT_VICTIM || g_at == AT_SCENE || (g_at == AT_AUCTION && g_a_on)))) redraw();
}
// ---- the scene: one thing after another ----
static void scene_done(void *r, int st, void *a);
static void scene_go(enum scene_op op) {
    g_scene = (struct scene_job){.op = op, .who = g_v.who, .pose = g_v.pose, .code = G_CANCELLED};
    g_scening = phone_job(scene_run, &g_scene, scene_done) > 0;
}
static void scene_done(void *r, int st, void *a) {
    (void)r; (void)a; g_scening = 0;
    if (st != PHONE_JOB_DONE || !explain(g_scene.code)) { g_nnext = 0; redraw(); return; }
    int them = g_v.at && g_scene.who.a == g_v.who.a && g_scene.who.b == g_v.who.b;
    if (g_scene.op == SC_POSE && them) { g_v.posed = 1; g_v.loose = 0; status("Hold still..."); }
    if (g_scene.op == SC_BLOOD && them) { g_v.bloody = 1; status("That won't come out"); }
    if (g_scene.op == SC_STORM) { g_storm = 1; status("Midnight. Nobody can hear them"); }
    if (g_scene.op == SC_CALM) { g_storm = 0; status("Morning. As if nothing happened"); }
    if (g_nnext) { enum scene_op op = (enum scene_op)g_next[--g_nnext]; if (op == SC_STORM || (g_v.at == LOOSE && !g_v.dead)) { scene_go(op); return; } g_nnext = 0; }
    redraw();
}
// ---- tied up, in the car, picked up ----
static void force_done(void *r, int st, void *a) {
    (void)r; (void)a; g_forcing = 0; char b[96]; struct force_job *f = &g_force; struct who w = {f->who[0], f->who[1]};
    if (st != PHONE_JOB_DONE) return;
    int them = g_v.at && w.a == g_v.who.a && w.b == g_v.who.b;
    if (f->op == F_SCARE) {
        g_quiet = 0; if (!f->ok || !g_scare || g_v.at) return;
        g_scare = 0; taken(w, f->male); g_v.at = LOOSE; g_v.scared = 1; snprintf(b, sizeof b, "%s gives up. Don't move...", g_v.name); news(b); force(F_TIE); if (g_at == AT_HOME) { g_row_at[AT_VICTIM] = 0; if (phone_shown() == 1) go(AT_VICTIM); else redraw(); } return;
    }
    if (f->op == F_HOLD) { g_quiet = 0; if (them && f->x != 0) { g_v.x = f->x; g_v.y = f->y; } return; }
    if (f->op == F_FIND) { if (g_c.on) { g_c.found = f->ok; if (f->ok) { g_c.at.x = f->bx; g_c.at.y = f->by; show_way(&g_c.at); news("There's a bag here. That's yours"); } else news("Go to the exact spot"); redraw(); } return; }
    if (f->op == F_GRAB) { if (!f->ok) { g_c.on = 1; news("Keep the phone out until it's done"); return; } g_carry = 1; g_carry_end = phone_now() + 12; pay(g_waiting > WALLET_MAX - 1 ? WALLET_MAX - 1 : g_waiting); return; }
    if (f->op == F_DROP) return;
    if (f->op == F_SIT) { g_quiet = 0; if (them && !f->ok && g_v.inside && ++g_v.inside > 6) { g_v.inside = 0; g_v.at = LOOSE; snprintf(b, sizeof b, "%s won't stay in the car", g_v.name); news(b); redraw(); } else if (them && f->ok && g_v.inside) g_v.inside = 1; return; }
    if (f->op == F_PICKUP) {
        if (!g_d.kind || g_d.money) return;
        if (f->ok) { g_d.money = phone_now() + PAY_S; news(g_d.kind == J_FAMILY ? "The family has them back. Wait for the money" : "The buyer drives off. Wait for the money"); over(g_d.kind == J_FAMILY ? B_PAID : B_SOLD); forget(); }
        else { snprintf(b, sizeof b, "%s. Walk away instead", f->why); news(b); redraw(); }
        return;
    }
    if (!f->ok) {
        if (f->op == F_BAG && g_bagging) { g_bagging = 0; snprintf(b, sizeof b, "%s is tied up. No bag around here", g_v.name); news(b); } else news(f->why);
        redraw(); return;
    }
    if (f->op == F_TIE) {
        if (!them) { if (g_v.at) return; taken(w, f->male); }
        g_v.at = LOOSE; g_v.tied = 1; g_v.loose = 0; g_v.x = f->x; g_v.y = f->y;
        if (!g_v.bagged) { g_bagging = 1; force(F_BAG); if (!g_forcing) g_bagging = 0; }      // and the bag right after
        if (g_at == AT_HOME && phone_shown() == 1) { enter(AT_VICTIM); return; }
    } else if (them && (f->op == F_BAG || f->op == F_UNBAG)) { g_v.bagged = f->op == F_BAG; snprintf(b, sizeof b, "%s is tied up, bag on", g_v.name); if (g_bagging) news(b); else status(g_v.bagged ? "Lights out. Not right? Shift it" : "They can see you again"); g_bagging = 0; }
    else if (them) { g_v.x = f->x; g_v.y = f->y; g_v.at = f->op == F_PUSH ? TRUNK : LOOSE; g_v.inside = f->op == F_PUSH; if (f->op == F_PUSH) { g_car.a = f->car[0]; g_car.b = f->car[1]; } g_v.was_in = 1; g_v.sure = 0; news(f->op == F_PUSH ? "They're in your car" : "Out. On the ground"); }
    redraw();
}
// ---- someone, not something: they talk to you while you're there, about who's waiting for them. After a while they stop ----
static void life_done(void *r, int st, void *a) {
    (void)r; (void)a; g_living = 0; if (!g_life.trying) return;
    int i = (int)g_life.op; g_life.trying = 0;
    if (st != PHONE_JOB_DONE || !g_life.ok) { g_can[i] = 3; g_tried = -1; phone_pref_set_int(LIFE_KEY[i], 3); news(i == L_VOICE ? "They stay silent. It stays off" : "Nothing happened. It stays off"); }
    else { g_mode[i] = g_life.way; news(g_life.ok > 0 ? "The game says it worked. Did it?" : "The game can't tell. Did you see it?"); }
    if (g_at == AT_LIFE) redraw();
}
static void life(enum life op, int trying) {
    if (g_living) return;
    g_life = (struct life_job){.op = op, .who = g_v.who, .way = g_mode[op], .trying = trying}; g_living = phone_job(life_run, &g_life, life_done) > 0;
}
static int beside(void) {                                // close enough to hear them
    if (!g_v.at || g_v.dead || g_v.found || !(g_v.tied || g_v.scared) || g_d.placed) return 0;
    if (g_v.at == TRUNK) return g_v.inside != 0;
    return g_v.at == LOOSE && g_known && (g_v.x != 0 || g_v.y != 0) && hypotf(g_v.x - g_me.at.x, g_v.y - g_me.at.y) < 9;
}
static void talk_tick(double now) {
    if (!beside() || (g_at == AT_LIFE && phone_shown() == 1)) { if (g_talk < now + 4) g_talk = now + 4; return; }       // (nothing by itself while things are tried out)
    if (g_due && g_v.at == LOOSE && !g_living && !g_forcing) { int i = g_due & 1 << L_VOICE ? L_VOICE : L_SWEAT; g_due &= ~(1 << i); life((enum life)i, 0); return; }
    if (g_v.at == LOOSE && g_can[L_LOOK] == 1 && !g_living && !g_forcing && now >= g_eyes) { g_eyes = now + 9; life(L_LOOK, 0); return; }
    if (now < g_talk) return;
    uint32_t rnd = (g_v.seed ^ (uint32_t)(g_words + 1) * 40503u) * 2654435761u; char t[96], b[128]; uint32_t said = g_said;
    g_talk = now + 24 + rnd % 22;
    if (!words_next(&g_h, g_words, &said, g_v.rough, g_v.bagged, rnd, t, sizeof t)) { if (g_words < ENOUGH) g_words = ENOUGH; if (*g_last && strcmp(g_last, "They've stopped talking.")) { snprintf(g_last, sizeof g_last, "They've stopped talking."); if (g_at == AT_VICTIM) redraw(); } return; }
    snprintf(b, sizeof b, "%.*s: %s", (int)strcspn(g_v.name, " "), g_v.name, t);
    int st = phone_help_text(b); if (st == PHONE_TOAST_LIMITED || st == PHONE_TOAST_BUSY) { g_talk = now + 3; return; }
    g_said = said; g_words++; snprintf(g_last, sizeof g_last, "\"%s\"", t); if (g_at == AT_VICTIM) redraw();
    if (g_v.at == LOOSE) { if (g_can[L_VOICE] == 1 && g_words < 4) g_due |= 1 << L_VOICE; if (g_can[L_SWEAT] == 1 && !g_sweaty) { g_sweaty = 1; g_due |= 1 << L_SWEAT; } }
}
static enum force_op g_later; static int g_queued;            // pressed while it was only looking
static void force(enum force_op op) {
    if (g_forcing && g_quiet && op != F_HOLD && op != F_SIT && op != F_SCARE) { g_later = op; g_queued = 1; return; }
    if (g_forcing) { status("One moment, still busy..."); return; }
    memset(&g_force, 0, sizeof g_force); g_force.op = op; g_force.who[0] = g_v.who.a; g_force.who[1] = g_v.who.b; g_force.tied = g_v.tied || g_v.scared; g_force.x = g_v.x; g_force.y = g_v.y; g_force.car[0] = g_car.a; g_force.car[1] = g_car.b; g_force.high = g_high; g_force.turn = g_turn; g_force.family = g_d.kind == J_FAMILY; g_force.bx = g_c.at.x; g_force.by = g_c.at.y;
    g_forcing = phone_job(force_run, &g_force, force_done) > 0;
}
static void force_tick(double now) {
    if (g_queued && !g_forcing) { g_queued = 0; g_quiet = 0; force(g_later); }
    if (g_scare && (g_v.at || now > g_scare_end)) { g_scare = 0; if (!g_v.at) news("Nobody was held up"); if (g_at == AT_HOME) redraw(); }
    if (g_scare && !g_forcing && now >= g_scare_at) { g_scare_at = now + 0.6; g_quiet = 1; force(F_SCARE); }
    if (g_v.at == TRUNK && g_v.inside && !g_v.dead && !g_forcing && !g_d.placed && now >= g_hold) { g_hold = now + 1; g_quiet = 1; force(F_SIT); }      // they stay in the car
    if (g_v.at == LOOSE && g_v.tied && !g_v.dead && !g_v.posed && !g_forcing && !g_scening && now >= g_hold) { g_hold = now + 2.5; g_quiet = 1; force(F_HOLD); }      // they stay where you put them
    if (g_come && (!g_d.kind || !g_d.placed || g_d.money)) g_come = 0;
    if (g_come && (!g_forcing || g_quiet) && phone_shown() == 1) { g_come = 0; status("Here they come. Keep the phone out"); force(F_PICKUP); }
}
// ---- your money: in a bag at a place on your map. You drive there and pick it up ----
static void cash_start(void) {
    if (g_waiting <= 0) return;
    memset(&g_c, 0, sizeof g_c); g_c.on = 1; g_c.spot = pick_spot((uint32_t)g_waiting * 2654435761u + (uint32_t)g_paid * 7919u + 5);
    g_c.at = (struct place){SPOTS[g_c.spot].x, SPOTS[g_c.spot].y, SPOTS[g_c.spot].z, 0}; show_way(&g_c.at);
}
static void news_tick(double now) {                      // word gets back, in its own time
    if (now < g_news) return;
    g_news = now + 5; int new = 0; char b[96]; long t = (long)time(NULL);
    for (int i = g_nsales - 1; i >= 0; i--) { struct sale *q = &g_sale[i]; int n = stages_by(q, t); if (n > q->told) { q->told = n; new = 1; note(q->seed, M_WORD, 0); snprintf(b, sizeof b, "Word about %s", q->name); if (!(g_at == AT_STORY && g_one == i && phone_shown() == 1)) news(b); else q->seen = n; } }
    if (new) { sales_save(); if (g_at == AT_HOME || g_at == AT_SOLD || g_at == AT_STORY) redraw(); }
}
static void cash_tick(double now) {
    if (g_carry && now >= g_carry_end && !g_forcing) { g_carry = 0; force(F_DROP); return; }
    if (!g_c.on || g_forcing || g_busy || !g_known) return;
    float d = dist(&g_c.at);
    if (!g_c.looked && d < 70) { g_c.looked = 1; force(F_FIND); return; }
    if (g_c.looked && d < (g_c.found ? 3.0f : 8.0f)) { g_c.on = 0; news("Got it. Don't move..."); force(F_GRAB); }
}

// ---- the family, and the bidders ----
static void wait_for_them(enum what what, int sum) {
    int before = 0; for (int i = 0; i < g_h.nmoments; i++) before |= g_h.moment[i].what == M_CALLED;
    if (!before) note(g_v.seed, M_CALLED, 0);
    note(g_v.seed, what, sum); g_v.answer = phone_now() + deal_wait(&g_v.deal); status("Calling the family..."); enter(AT_FAMILY);
}
static void family_tick(double now) {
    if (!g_v.at || !g_v.answer || now < g_v.answer) return;
    struct deal *d = &g_v.deal; char to[24];
    g_v.answer = 0; deal_answer(d); news(d->line);
    if (d->state == D_AGREED) note(g_v.seed, M_YES, d->asked);
    else if (d->state == D_OFF) { note(g_v.seed, M_HUNGUP, 0); if (d->kind != COLD) note(g_v.seed, M_POLICE, 0); }
    else if (d->asked > 0) note(g_v.seed, d->offer ? M_OFFER : M_NO, d->offer);
    if (d->state == D_AGREED) { snprintf(to, sizeof to, "Their %s", g_v.kin); g_a_on = 0; drop_start(J_FAMILY, d->asked, d->trap, to, g_v.name); if (g_at == AT_FAMILY || g_at == AT_AUCTION) enter(AT_VICTIM); }
    if (d->state == D_OFF && d->kind != COLD) trace(&g_me.at, d->kind == SLY ? 3 : 2);
    if (g_at == AT_FAMILY) redraw();
}
static void auction_start(void) {
    uint32_t s = g_v.seed * 48271u + (uint32_t)g_seen;
    auction_people(&g_a, &g_v.is, s, g_v.posed);
    g_a_on = 1; g_a_end = phone_now() + AUCTION_S; g_a_next = phone_now() + 3; status("Your listing is online"); g_row_at[AT_AUCTION] = 0; go(AT_AUCTION);
}
static void auction_tick(double now) {
    if (!g_a_on || !g_a_next || now < g_a_next) return;
    int who = now < g_a_end ? auction_step(&g_a) : -1; char b[96];
    if (who < 0) {
        if (g_a.top < 0) { g_a_on = 0; news("Nobody wants this one"); redraw(); return; }
        g_a_next = 0; snprintf(b, sizeof b, "Going, going... %s offers %s", bidder_name(&g_a, g_a.top), cash(g_a.amount)); news(b);
    } else { g_a_next = now + auction_wait(&g_a); if (g_at == AT_AUCTION) { snprintf(b, sizeof b, "%s: %s", bidder_name(&g_a, who), bidder_line(&g_a, who)); status(b); } }
    if (g_at == AT_AUCTION) redraw();
}

// ---- the money ----
static void screened(void *r, int st, void *a) { (void)r; (void)a; g_screen_id = 0; if (st == PHONE_JOB_DONE && !g_screen.found) { char b[96]; snprintf(b, sizeof b, "You have %s. It shows once you buy something", cash(g_screen.now)); news(b); } }
static void pay(int sum);
static void paid(void *r, int st, void *a) {
    (void)r; (void)a; g_busy = 0; char b[96];
    if (st != PHONE_JOB_DONE) g_pay.code = G_CANCELLED;
    if (g_pay.code == G_OK || g_pay.code == G_FULL) g_wallet = g_pay.wallet;
    if (g_pay.code == G_FULL && g_paying && g_wallet < WALLET_MAX) { pay((int)(WALLET_MAX - g_wallet)); return; }      // what still fits
    if (explain(g_pay.code)) {
        if (g_paying) { g_waiting -= g_paying; save(); snprintf(b, sizeof b, "%s added. You have %s now", cash(g_paying), cash(g_pay.wallet)); news(b); if (!g_waiting) memset(&g_c, 0, sizeof g_c);
            if (!g_screen_id) { g_screen = (struct screen_job){.was = g_pay.was, .bank = g_pay.bank, .now = g_pay.wallet}; int id = phone_job(screen_run, &g_screen, screened); g_screen_id = id > 0 ? id : 0; }      // the amount the game shows
        } else status("Is that what the game says too?");
    }
    redraw();
}
static void pay(int sum) { if (g_screen_id) phone_job_cancel(g_screen_id); g_pay = (struct pay_job){.change = sum, .code = G_CANCELLED}; g_paying = sum; g_busy = phone_job(pay_run, &g_pay, paid) > 0; status(!g_busy ? "Try again" : sum ? "Collecting..." : "Counting..."); }

static int free_hands(void) { if (!g_d.kind) return 1; status("Finish your other delivery first"); return 0; }
static void press(int r) {
    if (r < 0 || r >= ROWS || g_settle) return;
    int w = g_what[r]; struct deal *d = &g_v.deal;
    g_row_at[g_at] = r;
    if (g_sure && g_sure != w) { g_sure = 0; redraw(); }
    switch (w) {
    case NOTHING: return;
    case GO_VICTIM: status(g_v.dead ? "Dead. Nobody pays for that" : yours() ? "Family, or the highest bidder?" : "Get them in a trunk first"); enter(AT_VICTIM); return;
    case GO_SOLD: status("You did this"); enter(AT_SOLD); return;
    case TIP: {
        struct sale *q = &g_sale[g_one]; if (g_at != AT_STORY || q->tipped || q->home || q->told >= STAGES) return;
        if (g_sure != w) { g_sure = w; redraw(); return; }
        g_sure = 0; q->tipped = 1; note(q->seed, M_TIP, 0); sales_save(); trace(&g_me.at, 2); status("You told them where to look. Now get away"); redraw(); return;
    }
    case GO_WALLET: g_kin_of = g_at == AT_STORY ? g_sale[g_one].seed : g_v.seed; g_thing = 0; status("Somebody's whole life, in a pocket"); enter(AT_WALLET); return;
    case NEXT: g_thing++; redraw(); return;
    case GO_LIFE: g_tried = -1; status("Try them one by one"); enter(AT_LIFE); return;
    case YES: case NO: { int i = g_tried; if (i < 0 || g_living) return; g_tried = -1; g_can[i] = w == YES ? 1 : 2; phone_pref_set_int(LIFE_KEY[i], g_can[i]); if (i == L_LOOK) phone_pref_set_int("life_look_way", g_mode[i]); if (i == L_VOICE) phone_pref_set_int("life_voice_way", g_mode[i]); status(w == YES ? "It stays on" : i == L_LOOK ? "Off. Try again: there's another way" : "It stays off"); if (w == NO && i == L_LOOK) g_mode[i] = (g_mode[i] + 1) % 4; redraw(); return; }
    case GO_KIN: g_kin_of = g_at == AT_STORY ? g_sale[g_one].seed : g_v.seed; status("These people have names too"); enter(AT_KIN); return;
    case GO_HOW: enter(AT_HOW); return;
    case GO_CHECK: status("The last things tried are at the top"); enter(AT_CHECK); return;
    case COLLECT:
        if (g_c.on) { status("Setting your waypoint..."); show_way(&g_c.at); return; }
        if (!g_known) { status("Load into story mode first"); return; }
        cash_start(); status("It's in a bag. Drive there"); redraw(); return;
    case DIRECT: case WALLET: {
        if (g_busy) { status("One moment, still busy..."); return; }
        if (w == DIRECT) memset(&g_c, 0, sizeof g_c);
        int sum = w == DIRECT ? g_waiting : 0; if (sum > WALLET_MAX - 1) sum = WALLET_MAX - 1;
        pay(sum); return;
    }
    case STOWED:
        if (!g_v.at) { if (!g_foe_ok) return; taken(g_foe, g_foe_male); }
        g_v.at = TRUNK; g_v.sure = g_v.was_in = 1; g_v.loose = 0; status("Family, or the highest bidder?"); enter(AT_VICTIM); return;
    case WAY: status("Setting your waypoint..."); show_way(&g_d.at); return;
    case HIDE:
        if (!g_known) { status("Load into story mode first"); return; }
        if (g_hide.set && g_sure != w) { g_sure = w; status("Setting your waypoint..."); show_way(&g_hide.at); redraw(); return; }
        g_sure = 0; g_hide.set = 1; g_hide.at = g_me.at; save(); status("This is your hideout now"); redraw(); return;
    case SCARE: if (g_v.at) return; g_scare = !g_scare; g_scare_end = phone_now() + 90; status(g_scare ? "Phone away, aim a gun at them. The rest follows" : "Never mind"); redraw(); return;
    case TIE: if (g_forcing && !g_quiet) return; g_scare = 0; if (g_v.at && g_v.at != LOOSE) return; status("Hold still..."); force(F_TIE); redraw(); return;
    case STORM: if (g_scening || g_nnext) return; scene_go(g_storm ? SC_CALM : SC_STORM); return;
    case CANCEL:
        if (!g_d.kind || g_d.money) return;
        if (g_sure != w) { g_sure = w; redraw(); return; }
        g_sure = 0; if (g_d.kind == J_FAMILY) { d->state = D_OFF; note(g_v.seed, M_BROKE, 0); note(g_v.seed, M_POLICE, 0); trace(&g_me.at, 2); } else status("Deal cancelled");
        memset(&g_d, 0, sizeof g_d); redraw(); return;
    case LEFT_IT:
        if (!g_d.kind || g_d.placed) return;
        if (!near_it(&g_d.at, THERE_M)) { status("This isn't the drop point"); return; }
        if ((g_v.at == HELD || (g_v.at == TRUNK && !g_v.sure))) { status("Take them out and put them down first"); return; }
        placed(); redraw(); return;
    case START: if (g_a_on || !yours()) return; auction_start(); return;
    case ACCEPT: {
        if (!g_a_on || g_a.top < 0 || !free_hands()) return;
        char b[96]; const char *to = bidder_name(&g_a, g_a.top);
        drop_start(J_PERSON, g_a.amount, g_a.b[g_a.top].scam, to, g_v.name); g_a_on = 0;
        snprintf(b, sizeof b, "Sold to %s. Go to the drop point", to); status(b); enter(AT_VICTIM); return;
    }
    }
    if (w >= SOLD && w < SOLD + g_nsales && g_at == AT_SOLD) { g_one = w - SOLD; g_sale[g_one].seen = g_sale[g_one].told; sales_save(); status(g_sale[g_one].home == B_DEAD ? "They won't be coming home" : g_sale[g_one].home ? "They came home. Sort of" : "This is what you sold"); enter(AT_STORY); return; }
    if (!g_v.at) return;
    if (w >= TRY && w < TRY + NLIVES && g_at == AT_LIFE) {
        int i = w - TRY; if (g_living) { status("One moment, still busy..."); return; }
        if (g_can[i] == 1) { g_can[i] = 2; phone_pref_set_int(LIFE_KEY[i], 2); status("Off"); redraw(); return; }
        if (g_v.at != LOOSE || !g_v.tied || g_v.dead) { status("Tie them up on the ground first"); return; }
        g_tried = i; status(i == L_VOICE ? "Listen. It takes a moment..." : "Watch them..."); life((enum life)i, 1); redraw(); return;
    }
    if (g_v.answer && ((w >= ASK && w < ASK + NPRICES) || w == OFFER || w == TALK || w == THREATEN || w == PHOTO)) return;
    if (w >= ASK && w < ASK + NPRICES && g_at == AT_FAMILY) { deal_ask(d, PRICE[w - ASK]); wait_for_them(M_ASKED, d->asked); return; }
    switch (w) {
    case GO_FAMILY: if (!free_hands()) return; if (!yours()) { status("Tie them up, or get them in a trunk"); return; } status(*d->line ? d->line : "What is this one worth to them?"); enter(AT_FAMILY); return;
    case GO_AUCTION: if (!free_hands()) return; if (!yours()) { status("Tie them up, or get them in a trunk"); return; } status("The better the match, the higher they go"); enter(AT_AUCTION); return;
    case OFFER: deal_ask(d, d->offer); wait_for_them(M_ASKED, d->asked); return;
    case TALK: deal_talk(d); wait_for_them(M_HEARD, 0); return;
    case THREATEN: deal_threaten(d); wait_for_them(M_THREAT, 0); return;
    case PHOTO: if (!g_v.posed) { status("Set the scene first"); return; } deal_photo(d, g_v.rough); wait_for_them(g_v.rough ? M_HURT : M_PHOTO, 0); return;
    case GO_SCENE: status("Make them look worth it"); enter(AT_SCENE); return;
    case BAG: if ((g_forcing && !g_quiet) || g_v.at != LOOSE) return; status(g_v.bagged ? "Off it goes" : "Looking for a bag..."); force(g_v.bagged ? F_UNBAG : F_BAG); return;
    case BAG_UP: case BAG_DOWN: case BAG_TURN:
        if ((g_forcing && !g_quiet) || !g_v.bagged) return;
        if (w == BAG_TURN) g_turn = (g_turn + 1) % 4; else g_high += w == BAG_UP ? 1 : -1;
        phone_pref_set_int("bag_high", g_high); phone_pref_set_int("bag_turn", g_turn); force(F_BAG); return;
    case PUSH: if ((g_forcing && !g_quiet) || g_v.at != LOOSE) return; status("Get in!"); force(F_PUSH); redraw(); return;
    case GET_OUT: if ((g_forcing && !g_quiet) || g_v.at != TRUNK) return; status("Out!"); g_v.inside = 0; force(F_OUT); redraw(); return;
    case ALL: if (g_scening || g_nnext || g_v.at != LOOSE || g_v.dead) return; g_v.pose = 1; g_next[0] = SC_BLOOD; g_next[1] = SC_POSE; g_nnext = 2; status("Midnight..."); scene_go(SC_STORM); redraw(); return;
    case POSE: if (g_scening || g_nnext || g_v.at != LOOSE || g_v.dead) return; if (g_v.posed) g_v.pose = (g_v.pose + 1) % ROUGH; scene_go(SC_POSE); return;
    case GO_ROUGH: if (g_scening || g_nnext || g_v.at != LOOSE || g_v.dead) return; g_v.pose = ROUGH; g_v.rough = 1; g_next[0] = SC_BLOOD; g_next[1] = SC_BLOOD; g_nnext = 2; status("You look away. Then you look back"); scene_go(SC_POSE); redraw(); return;
    case BLOODY: if (g_scening || g_nnext || g_v.at != LOOSE) return; scene_go(SC_BLOOD); return;
    case DROP: if (g_sure != w) { g_sure = w; redraw(); return; } status("You never saw them"); if ((g_v.tied || g_v.scared || g_v.posed) && !g_scening) scene_go(SC_FREE); over(g_v.dead ? B_DEAD : B_FREE); forget(); g_row_at[AT_HOME] = 0; go(AT_HOME); phone_page(PAGE_HOME); return;
    }
}
static int sale_of(uint32_t seed) { for (int i = 0; i < g_nsales; i++) if (g_sale[i].seed == seed) { g_one = i; return AT_STORY; } return AT_HOME; }

// ---- what's going on right now, in families.txt too: the app can be restarted halfway. The person only lives as long as the game does ----
static void case_text(char *o, size_t n) {
    struct deal *d = &g_v.deal; size_t k = 0; o[0] = 0;
    if (g_v.at) k += (size_t)snprintf(o, n, "X\tcase\t%d\t%llu\t%llu\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", phone_game_pid(), (unsigned long long)g_v.who.a, (unsigned long long)g_v.who.b, g_v.seed, (int)g_v.at, g_v.male, g_v.rough, g_v.sure, g_v.found, g_v.dead, g_v.inside != 0, g_v.tied, g_v.scared, g_v.bagged, g_v.posed, g_v.pose, g_v.bloody,
        (int)d->state, d->worth, d->asked, d->offer, d->patience, d->stalls, d->talked, d->threatened, d->seen, d->trap);
    if (g_v.at && g_words) k += (size_t)snprintf(o + k, n - k, "X\ttalk\t%d\t%u\t%d\n", g_words, g_said, g_sweaty);
    if (g_d.kind) snprintf(o + k, n - k, "X\tjob\t%d\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%s\n", phone_game_pid(), g_d.seed, (int)g_d.kind, g_d.spot, g_d.sum, g_d.scam, g_d.placed, g_d.money != 0, g_d.to, g_d.name);
}
static void case_back(void) {                            // from before the app started
    int pid, at, male, rough, sure, found, dead, inside, tied, scared, bagged, posed, pose, bloody, state, kind, money, n; unsigned long long a, b; unsigned seed; struct deal d; char text[96];
    const char *job = strstr(g_was_case, "X\tjob\t"); g_was = 0; g_dirty = 1; if (g_v.at || g_d.kind) return;
    memset(&g_d, 0, sizeof g_d);
    if (job && (n = sscanf(job, "X\tjob\t%d\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%23[^\t]\t%39[^\n]", &pid, &g_d.seed, &kind, &g_d.spot, &g_d.sum, &g_d.scam, &g_d.placed, &money, g_d.to, g_d.name)) == 10 && (kind == J_FAMILY || kind == J_PERSON) && g_d.spot >= 0 && g_d.spot < NSPOTS && g_d.sum > 0 && g_d.sum < 1000000 && (money || pid == phone_game_pid())) {
        g_d.kind = (enum job)kind; g_d.at = (struct place){SPOTS[g_d.spot].x, SPOTS[g_d.spot].y, SPOTS[g_d.spot].z, 0}; if (money) g_d.money = phone_now() + PAY_S; else if (g_d.placed) g_come = 1;
    } else memset(&g_d, 0, sizeof g_d);
    deal_start(&d, 1);
    if (sscanf(g_was_case, "X\tcase\t%d\t%llu\t%llu\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d", &pid, &a, &b, &seed, &at, &male, &rough, &sure, &found, &dead, &inside, &tied, &scared, &bagged, &posed, &pose, &bloody,
        &state, &d.worth, &d.asked, &d.offer, &d.patience, &d.stalls, &d.talked, &d.threatened, &d.seen, &d.trap) != 27 || !seed || at < HELD || at > LOOSE || pose < 0 || pose >= NPOSES || state < D_NEW || state > D_OFF || d.stalls < 0 || d.seen < 0) { if (!g_d.money) memset(&g_d, 0, sizeof g_d); goto out; }
    person(seed, male != 0); d.kind = g_v.deal.kind; d.rng = g_v.deal.rng + (uint32_t)g_was_h.nmoments; if (!d.rng) d.rng = 1; d.state = (enum deal_state)state; d.line = ""; g_v.deal = d;
    g_v.who = (struct who){a, b}; g_v.at = (enum where)at; g_v.rough = rough; g_v.sure = sure; g_v.found = found; g_v.dead = dead; g_v.inside = inside; g_v.tied = tied; g_v.scared = scared; g_v.bagged = bagged; g_v.posed = posed; g_v.pose = pose; g_v.bloody = bloody; g_v.was_in = 1;
    g_h = g_was_h; g_since = phone_now(); quiet(); { const char *t = strstr(g_was_case, "X\ttalk\t"); if (t && (sscanf(t, "X\ttalk\t%d\t%u\t%d", &g_words, &g_said, &g_sweaty) != 3 || g_words < 0)) quiet(); }
    if (g_h.seed != seed) { household_make(&g_h, seed, g_v.name, g_v.is.age, g_v.male, (int)d.kind, family_needs(seed, g_v.is.age), -1); remember(&g_h, M_TAKEN, 0, (long)time(NULL)); }
    g_v.kin = tie_word(&g_h, 0); if (d.state == D_WAITING) g_v.answer = phone_now() + deal_wait(&g_v.deal);
    if (pid == phone_game_pid()) { snprintf(text, sizeof text, "You still have %s", g_v.name); news(text); }
    else { snprintf(text, sizeof text, dead ? "%s was found" : "%s got away while you were gone", g_v.name); news(text); over(dead ? B_DEAD : B_FREE); forget(); }
out:
    redraw();
}
static void homes_load(void) {
    g_nhomes = memory_load(phone_dir(), g_home, SALES, &g_was_h, g_was_case); g_was = g_was_case[0] != 0;
    for (int i = 0; i < g_nsales; i++) {                 // sold before there were families: they get theirs now
        struct sale *q = &g_sale[i]; struct deal d; int first = -1; static const struct { const char *to; int tie; } T[] = {{"Their mother", T_MOTHER}, {"Their father", T_FATHER}, {"Their brother", T_BROTHER}, {"Their sister", T_SISTER}, {"Their cousin", T_COUSIN}};
        if (!q->seed || family_of(q->seed) || g_nhomes >= SALES) continue;
        for (unsigned k = 0; k < sizeof T / sizeof *T; k++) if (!strcmp(q->to, T[k].to)) first = T[k].tie;
        struct household *h = &g_home[g_nhomes++]; deal_start(&d, DEAL_SEED(q->seed)); household_make(h, q->seed, q->name, q->age, q->male, (int)d.kind, family_needs(q->seed, q->age), first);
        remember(h, M_TAKEN, 0, q->when - 600); remember(h, q->home ? M_HOME : M_SOLD, 0, q->when); g_dirty = 1;
    }
}
static void homes_tick(double now) {
    if (g_was) { if (phone_game_pid()) case_back(); return; }
    if (now < g_kept) return;
    char b[EXTRA]; g_kept = now + 1; case_text(b, sizeof b); if (!g_dirty && !strcmp(b, g_case)) return;
    if (memory_save(phone_dir(), g_home, g_nhomes, g_v.at ? &g_h : NULL, b)) { g_dirty = 0; memcpy(g_case, b, sizeof g_case); } else g_kept = now + 10;
}
static void *look_run(void *a) { (void)a; watch_run(&g_watch); g_me.code = G_CANCELLED; struct place_job p = {0}; place_read(&p); if (p.code == G_OK) g_me = p; return NULL; }
void app_init(void) { load(); sales_load(); homes_load(); g_high = phone_pref_int("bag_high", 0); g_turn = phone_pref_int("bag_turn", 0) & 3; for (int i = 0; i < NLIVES; i++) g_can[i] = phone_pref_int(LIFE_KEY[i], 0) & 3; g_mode[L_LOOK] = phone_pref_int("life_look_way", 0) & 3; g_mode[L_VOICE] = phone_pref_int("life_voice_way", 0); status("Welcome back. You were never here"); go(AT_HOME); }
void app_tick(double now) {
    if (g_settle && now >= g_settle) { g_settle = 0; phone_list_count(0, g_shown = g_rows); phone_list_focus(0, g_focus); }
    if (!g_busy && !g_watching && now >= g_look) {
        g_look = now + 2; g_watch.victim = g_v.at ? g_v.who : g_foe_ok ? g_foe : (struct who){0, 0}; g_watch.mine = g_v.at != NOBODY; g_watch.code = G_CANCELLED;
        g_watching = phone_job(look_run, NULL, watched) > 0;
    }
    family_tick(now); auction_tick(now); police_tick(now); cash_tick(now); news_tick(now); force_tick(now); homes_tick(now); talk_tick(now); picture_tick(now);
}
void app_event(int ev) {
    if (PHONE_EV_IS_ROW(ev)) press(PHONE_EV_ROW_OF(ev));
    else if (PHONE_EV_IS_ROW_FOCUS(ev)) { if (!g_settle) g_focus = PHONE_EV_ROW_OF(ev); }
    else if (ev == PHONE_EV_PAGE(PAGE_HOME)) { if (g_at != AT_HOME) { if (phone_now() - g_opened < 0.6) phone_page(PAGE_SUB); else go((g_at == AT_FAMILY || g_at == AT_AUCTION || g_at == AT_SCENE) && g_v.at ? AT_VICTIM : g_at == AT_STORY ? AT_SOLD : g_at == AT_LIFE && g_v.at ? AT_VICTIM : g_at == AT_KIN || g_at == AT_WALLET ? g_v.at && g_kin_of == g_v.seed ? AT_VICTIM : sale_of(g_kin_of) : AT_HOME); } }
    else if (ev == PHONE_EV_SHOWN) { g_shows = -1; if (g_at != AT_HOME) phone_page(PAGE_SUB); g_settle = phone_now() + SETTLE_S; }
    else if (ev == PHONE_EV_GAME) { g_wallet = g_shows = -1; if (g_v.at) { status("The game restarted. They're gone"); over(g_v.dead ? B_DEAD : B_FREE); } if (!g_d.money) no_deal(); g_t.on = g_known = g_storm = g_nnext = g_scare = g_come = g_bagging = 0; g_car = (struct who){0, 0}; memset(&g_c, 0, sizeof g_c); forget(); }
}
