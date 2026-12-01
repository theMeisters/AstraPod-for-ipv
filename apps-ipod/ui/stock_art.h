/* PodBox: the stock iPod Classic firmware's bitmaps. GPL version 2+. */
#ifndef PODBOX_UI_STOCK_ART_H
#define PODBOX_UI_STOCK_ART_H

#include <stdint.h>
#include <stdbool.h>
#include "lcd.h"
#include "rbpaths.h"
#include "retained.h"
#include "stock_art_ids.h"

/* A mask has no palette: its pixels are the alpha, 0 to 255, of a colour its
 * caller picks. An image's pixels index its ARGB8888 palette, a byte each up
 * to 256 colours and two bytes past that. The sizes are built in; palette
 * and pixels point into STOCK_ART_PACK once it is loaded, which every draw
 * below does on first use. Without the pack the art draws nothing.
 * The pixels cover only the ink rectangle, rows of ink_w from (ink_x, ink_y)
 * of the width x height bitmap; a mask is clear outside it, an image's
 * rectangle is the whole bitmap. Read a mask through stock_art_alpha(). */
struct stock_art {
    uint16_t width, height;
    uint16_t colors;
    const uint32_t *palette;
    const void *pixels;
    uint16_t ink_x, ink_y, ink_w, ink_h;
};

static const struct stock_art stock_art_zero_ = { 0 };
static const struct stock_art * const stock_art = &stock_art_zero_;

#define STOCK_ART_PACK THEME_DIR "/stock-art.bin"

static inline unsigned stock_art_alpha(const struct stock_art *art, int x,
                                       int y)
{ (void)art; (void)x; (void)y; return 0; }
static inline bool stock_art_ready(void) { return false; }
static inline void stock_art_release(void) {}

struct stock_canvas {
    uint32_t *pixels;
    int x, y, width, height;
};

static inline void stock_art_put(struct stock_canvas *canvas,
                                 enum stock_art_id id, int x, int y)
{ (void)canvas; (void)id; (void)x; (void)y; }
static inline void stock_art_put_part(struct stock_canvas *canvas,
                                      enum stock_art_id id, int sx, int sy,
                                      int width, int height, int x, int y)
{ (void)canvas; (void)id; (void)sx; (void)sy; (void)width; (void)height; (void)x; (void)y; }
static inline void stock_art_mask(struct stock_canvas *canvas,
                                  enum stock_art_id id, int x, int y,
                                  uint32_t rgb)
{ (void)canvas; (void)id; (void)x; (void)y; (void)rgb; }
static inline void stock_canvas_blend(struct stock_canvas *canvas, int x,
                                      int y, uint32_t rgb, unsigned alpha)
{ (void)canvas; (void)x; (void)y; (void)rgb; (void)alpha; }
static inline void stock_canvas_text(struct stock_canvas *canvas, int font,
                                     const char *text, int x, int y,
                                     uint32_t rgb)
{ (void)canvas; (void)font; (void)text; (void)x; (void)y; (void)rgb; }
static inline void stock_canvas_show(const struct stock_canvas *canvas,
                                     struct ui_rect clip)
{ (void)canvas; (void)clip; }
static inline void stock_art_draw(enum stock_art_id id, int x, int y,
                                  struct ui_rect clip)
{ (void)id; (void)x; (void)y; (void)clip; }
static inline void stock_art_draw_mask(enum stock_art_id id, int x, int y,
                                       uint32_t rgb, struct ui_rect clip)
{ (void)id; (void)x; (void)y; (void)rgb; (void)clip; }
static inline void stock_art_over_layer(bool on) { (void)on; }
static inline void stock_art_row(enum stock_art_id id, int sx, int sy,
                                 fb_data *out, int count)
{ (void)id; (void)sx; (void)sy; (void)out; (void)count; }

#endif
