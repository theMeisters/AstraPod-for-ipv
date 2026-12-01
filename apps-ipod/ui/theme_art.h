#ifndef THEME_ART_H
#define THEME_ART_H

#include <stdbool.h>
#include "native_theme.h"
#include "stock_art.h"

static inline bool ui_theme_art(const struct ui_theme *theme)
{ (void)theme; return false; }
static inline unsigned ui_art_battery_index(int percent)
{ (void)percent; return 0; }
static inline enum stock_art_id ui_art_battery(unsigned frame)
{ (void)frame; return (enum stock_art_id)0; }
static inline void ui_art_tile(enum stock_art_id id, int x, int y, int width,
                               bool flush, struct ui_rect clip)
{ (void)id; (void)x; (void)y; (void)width; (void)flush; (void)clip; }
static inline const uint32_t *ui_art_selection(int height)
{ (void)height; return NULL; }

#endif
