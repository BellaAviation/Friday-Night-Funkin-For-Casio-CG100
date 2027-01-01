#ifndef TUTORIAL_H
#define TUTORIAL_H
#include "cg.h"

/* Both maps are ordered left, down, up, right. Returns true for the key test. */
bool tutorial_menu(const uint8_t *nav, const uint8_t *keys, bool labels, bool motion);

#endif
