/* PodBox Fruit Company Ultra menu pane motion. GPL version 2+. */
#ifndef PODBOX_UI_ULTRA_PANE_H
#define PODBOX_UI_ULTRA_PANE_H

#include <stdbool.h>
#include "retained.h"

static inline bool ultra_pane_hold(struct ui_rect pane)
{ (void)pane; return false; }
static inline struct ui_rect ultra_pane_begin(void)
{ return (struct ui_rect){ 0, 0, 0, 0 }; }
static inline bool ultra_pane_active(void) { return false; }
static inline struct ui_rect ultra_pane_step(void)
{ return (struct ui_rect){ 0, 0, 0, 0 }; }
static inline void ultra_pane_repaint(struct ui_rect clip) { (void)clip; }
static inline int ultra_pane_deadline(void) { return 0; }
static inline void ultra_pane_cancel(void) {}

#endif
