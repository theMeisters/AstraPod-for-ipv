/* PodBox Fruit Company Ultra motion curves. GPL version 2+. */
#ifndef PODBOX_UI_ULTRA_H
#define PODBOX_UI_ULTRA_H

#include <stdbool.h>

/* Progress and results are Q10: 0 to UI_ULTRA_ONE. */
#define UI_ULTRA_ONE 1024

static inline int ui_ultra_spring(unsigned u) { (void)u; return UI_ULTRA_ONE; }
static inline int ui_ultra_back(unsigned u) { (void)u; return UI_ULTRA_ONE; }
static inline int ui_ultra_out(unsigned u) { (void)u; return UI_ULTRA_ONE; }
static inline int ui_ultra_mix(int from, int to, int weight)
{ (void)from; (void)weight; return to; }

#endif
