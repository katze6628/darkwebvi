// The workshop: parts, paint, repair and wash on a car that's in the world. Worker side: tune_run is a phone_job. It
// fills T, which the app loop reads once the job is done (one job at a time, so they never touch it together).
#pragma once
#include <stdint.h>
#include "spawn.h"

struct part_cat { uint32_t hash; const char *name; uint8_t group, wide; };   // wide: any car's parts of this kind fit (wheels)
extern const struct part_cat PART_CATS[];
#define NPART_CATS 111
enum { GR_WHEELS, GR_BODY, GR_LIGHTS, GR_LOOKS, GR_ENGINE, GR_INSIDE, GR_EXTRAS, NGROUPS };
enum { ZONE_ALL, ZONE_BODY, ZONE_2, ZONE_3, ZONE_TRIM, ZONE_5, NZONES };
#define NFAMILIES 15     // black, grey, .. pink, other
#define NWHEEL_TYPES 5   // street, muscle, off-road, retro, other

enum tune_op { TUNE_OPEN, TUNE_PARTS, TUNE_COLORS, TUNE_FIT, TUNE_PAINT, TUNE_REPAIR, TUNE_WASH, TUNE_READ, TUNE_STYLE, TUNE_OWN, TUNE_LAB, TUNE_QUICK, TUNE_KEEP, TUNE_WHERE };
enum lab { LAB_CLOWN, LAB_WHEELS, LAB_PARTS, LAB_STRIP, LAB_SHIELD, LAB_UNDO, NLABS };
struct tune_job {
    enum tune_op op;
    int cat, wheels;         // PARTS, FIT: an index into PART_CATS; the wheel type to list, -1: all
    int zone;                // COLORS, PAINT
    enum lab lab; int on;    // LAB; on: SHIELD. UNDO sets it: the paint went back too
    uint32_t token, paint;   // FIT: the part. PAINT: the colour. STYLE: the style
    int metres, way;         // WHERE: how far, and which way: 0 north, 1 north-east, .. 7 north-west
    enum spawn_code code;
};
#define PARTS_MAX 600
#define COLORS_MAX 4000
#define STYLES_MAX 128
struct part { uint32_t token; char name[48]; };
struct color { uint32_t token, paint, rgb; uint8_t family, shade; };         // shade: 0 dark, 1 plain, 2 bright, 3 light
struct tune {
    uint64_t car[2], model;
    uint8_t cats[NPART_CATS]; int ncats;         // the kinds of parts there's a choice of for this car
    uint32_t styles[STYLES_MAX]; int nstyles;    // complete looks the game has for this model
    struct part parts[PARTS_MAX]; int nparts;
    struct color colors[COLORS_MAX]; int ncolors;
    struct build fitted;                         // what's on it now
};
extern struct tune T;
int tune_is_fitted(uint32_t token);
void *tune_run(void *job);

// Living paint: one job per step, a moment apart, with the phone put away too. It keeps to the car it started on.
enum glow { GLOW_OFF, GLOW_RAINBOW, GLOW_POLICE, GLOW_DISCO, GLOW_SPEED, NGLOWS };
struct glow_job { enum glow mode; int first, step; enum spawn_code code; };     // first: pick the car
void *glow_run(void *job);
