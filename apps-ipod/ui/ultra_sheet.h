/* PodBox Fruit Company Ultra: sheet motion. GPL version 2+. */
#ifndef PODBOX_UI_ULTRA_SHEET_H
#define PODBOX_UI_ULTRA_SHEET_H

#include <stdbool.h>
#include "sheet.h"

static inline void ultra_sheet_begin(struct ui_sheet *sheet, bool open,
                                     const char *route)
{ (void)sheet; (void)open; (void)route; }
static inline bool ultra_sheet_paint(struct ui_sheet *sheet,
                                     const fb_data *backdrop,
                                     const fb_data *body,
                                     struct ui_rect bounds, bool changed,
                                     fb_data *output, int width, int height,
                                     void (*present)(void), unsigned frame)
{
    (void)sheet; (void)backdrop; (void)body; (void)bounds; (void)changed;
    (void)output; (void)width; (void)height; (void)present; (void)frame;
    return false;
}

#endif
