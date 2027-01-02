#ifndef TRACK_H
#define TRACK_H
#include "cg.h"

enum { L, D, U, R };
enum { RANDOM, TUTORIAL, BOPEEBO, FRESH, SONGS };
typedef struct { uint16_t step; uint8_t lane; uint16_t hold; } Note;
typedef struct {
    const Note *coach, *player;
    int demos, notes, first, step, end;
} Chart;

/* One external song stays resident from Ready through all retries. */
typedef enum { MISSING, INVALID, AVAILABLE, OUT_OF_MEMORY, NEED_STAGE } TrackStatus;
TrackStatus track_probe(int id);
TrackStatus track_load(int id, Chart *chart);
void track_unload(void);
void track_pose(int pose);
void track_icons(int x);
void track_title(void);

/* Both maps are ordered left, down, up, right. Returns true for the key test. */
bool tutorial_menu(const uint8_t *nav, const uint8_t *keys, bool labels, bool motion);

#endif
