/* PodBox Fruit Company Ultra Cover Flow. GPL version 2+. */
#ifndef COVERS_ULTRA_FLOW_H
#define COVERS_ULTRA_FLOW_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "lcd.h"
#include "stock_motion.h"
#include "stock_color.h"

#define ultra_flow_on false
static inline bool ultra_flow_sync(void) { return false; }

static inline void ultra_reflection_build(fb_data *out, const fb_data *cover,
                                          int size, int stride, fb_data bg)
{ (void)out; (void)cover; (void)size; (void)stride; (void)bg; }

static inline int ultra_flow_fog(const struct stock_flow *f, int album,
                                 uint32_t now, int32_t x)
{ (void)f; (void)album; (void)now; (void)x; return 0; }
static inline unsigned ultra_flow_light(int fog, int height, int centre)
{ (void)fog; (void)height; (void)centre; return 256; }

struct ultra_lit {
    uint32_t a, add;
};

static inline struct ultra_lit ultra_lit(unsigned light, fb_data target)
{
    unsigned a = light >> 3;
    return (struct ultra_lit){a, stock_color_lanes(target) * (32 - a) +
                                 0x02008010u};
}

static inline uint32_t ultra_lit_lanes(uint32_t lanes,
                                       const struct ultra_lit *lit)
{
    return ((lanes * lit->a + lit->add) >> 5) & STOCK_COLOR_LANES;
}

static inline fb_data ultra_lit_pixel(fb_data c, const struct ultra_lit *lit)
{
    uint32_t lanes = ultra_lit_lanes(stock_color_lanes(c), lit);
    return lanes | lanes >> 16;
}

static inline unsigned ultra_lit_run(const fb_data *src, fb_data *dst,
                                     int stride, int n, unsigned p, int dp,
                                     const struct ultra_lit *lit)
{ (void)src; (void)dst; (void)stride; (void)n; (void)dp; (void)lit; return p; }

struct ultra_lamp {
    int shade, recede, spec, spec_at;
    bool far_left;
};
static inline void ultra_lamp_aim(struct ultra_lamp *lamp,
                                  struct stock_pose pose,
                                  const struct stock_edge edge[2])
{ (void)lamp; (void)pose; (void)edge; }
static inline bool ultra_lamp_column(const struct ultra_lamp *lamp, int t,
                                     struct ultra_lit *lit)
{ (void)lamp; (void)t; (void)lit; return false; }

static inline bool ultra_still_restore(fb_data *at, size_t pixels, uint32_t key)
{ (void)at; (void)pixels; (void)key; return false; }
static inline void ultra_still_keep(const fb_data *at, size_t pixels,
                                    uint32_t key)
{ (void)at; (void)pixels; (void)key; }
static inline void ultra_still_drop(void) {}

static inline void ultra_sheet_compose(fb_data *out, const fb_data *back,
                                       const fb_data *front, unsigned frame,
                                       unsigned frames, bool rising)
{ (void)out; (void)back; (void)front; (void)frame; (void)frames; (void)rising; }

#endif
