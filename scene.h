// The scene: how they sit there, the blood, the storm. A worker's work.
#pragma once
#include "money.h"
#include "watch.h"
enum scene_op { SC_POSE, SC_FREE, SC_BLOOD, SC_STORM, SC_CALM };
#define NPOSES 7
#define ROUGH 6                                 // the one for when you've roughed them up
extern const char *const POSES[NPOSES];
struct scene_job { enum scene_op op; enum game_code code; struct who who; int pose; };
void *scene_run(void *job);
