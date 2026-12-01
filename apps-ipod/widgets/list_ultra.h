/* PodBox Fruit Company Ultra list motion. GPL version 2+.
 *
 * The list renderer asks these when ui_theme_ultra() holds: the spring the
 * selection bar and rows glide on, the glint across the bar once it
 * settles, the stock marquee run a pixel a refresh, and the scroll
 * indicator's fade. Each is a pure function of time; the renderer keeps
 * the clocks. */
#ifndef PODBOX_LIST_ULTRA_H
#define PODBOX_LIST_ULTRA_H

#include <stdbool.h>
#include <stdint.h>
#include "ui/retained.h"

static inline unsigned list_ultra_glide_frames(void) { return 0; }
static inline unsigned list_ultra_return_frames(void) { return 0; }
static inline int64_t list_ultra_spring(int64_t from, int64_t to,
                                        int64_t velocity, unsigned frame,
                                        unsigned frames)
{ (void)from; (void)velocity; (void)frame; (void)frames; return to; }
static inline int64_t list_ultra_return(int64_t from, int64_t to,
                                        unsigned frame, unsigned frames)
{ (void)from; (void)frame; (void)frames; return to; }

#define LIST_ULTRA_GLINT_WAIT 90000 /* us */
#define LIST_ULTRA_GLINT_FRAMES 24
static inline void list_ultra_glint(struct ui_rect clip, struct ui_rect bar,
                                    const uint16_t *rows, unsigned frame)
{ (void)clip; (void)bar; (void)rows; (void)frame; }

static inline unsigned list_ultra_marquee(unsigned frame, unsigned period)
{ (void)frame; (void)period; return 0; }
static inline unsigned list_ultra_marquee_next(unsigned frame, unsigned period)
{ (void)period; return frame + 1; }

#define LIST_ULTRA_FULL 256
static inline int list_ultra_indicator(uint32_t moved, int from, uint32_t hold)
{ (void)moved; (void)from; (void)hold; return 0; }
static inline bool list_ultra_indicator_moving(uint32_t moved, int from,
                                               uint32_t hold)
{ (void)moved; (void)from; (void)hold; return false; }
static inline void list_ultra_mix_row(uint16_t *dst, const uint16_t *src,
                                      int width, int level)
{ (void)dst; (void)src; (void)width; (void)level; }

#endif
