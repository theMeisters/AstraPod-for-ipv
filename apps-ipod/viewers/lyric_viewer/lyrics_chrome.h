/* Lightweight chrome for the lyrics page under style.lyrics=classic. GPL v2+.
 * Precomputes the white-to-grey-blue background row LUT and paints Now Playing's
 * native progress bar + elapsed/remaining times at the bottom of the screen. */
#ifndef LYRICS_CHROME_H
#define LYRICS_CHROME_H

#include <stdbool.h>
#include "lcd.h"
#include "ui/native_theme.h"
#include "ui/native_wps.h"
#include "ui/retained.h"

/* Nothing of the progress row draws at or below this row. */
#define LYRICS_STRIP_FLOOR (LCD_HEIGHT - 4)
#define LYRICS_STRIP_DROP (LYRICS_STRIP_FLOOR - WPS_CLASSIC_PROGRESS_TOP - \
                           WPS_CLASSIC_BAR_Y - WPS_CLASSIC_BAR_HEIGHT)
/* The progress row's top in the page, and the lyrics' bottom. */
#define LYRICS_STRIP_TOP (WPS_CLASSIC_PROGRESS_TOP + LYRICS_STRIP_DROP)

struct lyrics_chrome {
    struct ui_theme theme;
    fb_data rows[LCD_HEIGHT];
    unsigned time_fg;
    int time_font;
    char elapsed[16], remaining[16];
};

/* Snapshot the theme, build the row gradient LUT and load the time font. */
void lyrics_chrome_open(struct lyrics_chrome *chrome,
                        const struct ui_theme *theme);
void lyrics_chrome_close(struct lyrics_chrome *chrome);

/* Precomputed background pixel for screen row y. */
static inline fb_data lyrics_chrome_row(const struct lyrics_chrome *chrome,
                                        int y)
{
    if (y < 0) y = 0;
    else if (y >= LCD_HEIGHT) y = LCD_HEIGHT - 1;
    return chrome->rows[y];
}

/* Format elapsed/remaining times; returns true if either string changed. */
bool lyrics_chrome_times(struct lyrics_chrome *chrome, long elapsed,
                         long length);
/* Filled bar width in pixels for the current position. */
int lyrics_chrome_fill(long elapsed, long length);
/* Milliseconds until the bar gains a pixel or either time ticks. */
long lyrics_chrome_next_ms(long elapsed, long length);
/* Draw the progress row from screen row `top`, clipped above LYRICS_STRIP_FLOOR. */
void lyrics_chrome_strip(struct lyrics_chrome *chrome, int fill, int top,
                         struct ui_rect clip);

#endif
