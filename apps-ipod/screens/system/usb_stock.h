/* PodBox: the stock look's USB screen. GPL version 2+. */
#ifndef PODBOX_USB_STOCK_H
#define PODBOX_USB_STOCK_H

#include <stdbool.h>

static inline void usb_stock_open(void) {}
static inline bool usb_stock_draw(void) { return false; }
static inline void usb_stock_enter(void) {}
static inline void usb_stock_close(void) {}

#endif
