/* PodBox split-screen menu pane. GPL version 2+. */
#ifndef PODBOX_UI_MENU_PANE_H
#define PODBOX_UI_MENU_PANE_H

#include <stdbool.h>
#include "lcd.h"
#include "retained.h"
#include "widgets/list.h"

/* Under style.menu_pane=split a menu's rows and status bar take the left
 * half and the pane the right half, full height. Its shadow lies over the
 * last columns of the rows. */
#define MENU_PANE_X (LCD_WIDTH / 2)

struct stock_canvas;

struct menu_pane_content {
    enum list_pane_kind kind;
    int art;                    /* enum stock_art_id, or -1 */
    char title[96];
    char caption[96];
    /* LIST_PANE_PICTURE: the art's top-left on screen and the title's
     * baseline; the caption's lies 21 rows lower. */
    int x, y, baseline;
    /* LIST_PANE_PICTURE: drawn over the backdrop before the art, or NULL. */
    void (*paint)(struct stock_canvas *band);
    int stamp;                  /* a new value repaints the pane */
};

static inline bool menu_pane_themed(void) { return false; }
#if defined(HAVE_USBSTACK)
static inline void menu_pane_status(char *out, size_t size)
{ if (out && size) out[0] = '\0'; }
#endif
static inline void menu_pane_select(const struct menu_pane_content *content,
                                    unsigned identity)
{ (void)content; (void)identity; }
static inline void menu_pane_set_picture(const struct menu_pane_content *content)
{ (void)content; }
static inline struct ui_rect menu_pane_rect(void)
{ return (struct ui_rect){ 0, 0, 0, 0 }; }
static inline void menu_pane_paint(struct ui_rect clip) { (void)clip; }
static inline struct ui_rect menu_pane_step(void)
{ return (struct ui_rect){ 0, 0, 0, 0 }; }
static inline int menu_pane_deadline(void) { return TIMEOUT_BLOCK; }
static inline void menu_pane_page(bool split) { (void)split; }
static inline int menu_pane_split(void) { return 0; }
static inline void menu_pane_viewport_left(int depth) { (void)depth; }
static inline bool menu_pane_take_screen(void) { return false; }
static inline void menu_pane_backdrop(fb_data *buffer) { (void)buffer; }
static inline void menu_pane_shadow(fb_data *row, int y, int edge, int limit)
{ (void)row; (void)y; (void)edge; (void)limit; }

#endif
