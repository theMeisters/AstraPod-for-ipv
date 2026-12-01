/***************************************************************************
 * GNU General Public License (version 2+)
 *
 * Fruit Company's menu tree: the stock iPod Classic menus, in place of
 * AstraPod's main menu while the theme sets style.menu_tree=stock.
 ****************************************************************************/
#ifndef FRUIT_MENU_H
#define FRUIT_MENU_H

#include <stdbool.h>
#include "widgets/menu.h"
#include "widgets/list.h"

static inline bool fruit_menu_active(void) { return false; }
static inline const struct menu_item_ex *fruit_menu_root(void) { return NULL; }
static inline bool fruit_menu_owns(const struct menu_item_ex *menu)
{ (void)menu; return false; }
static inline bool fruit_menu_is_stock(const struct menu_item_ex *menu)
{ (void)menu; return false; }
static inline enum list_pane_kind fruit_menu_item_pane(
    const struct menu_item_ex *menu, const struct menu_item_ex *item, int *art)
{ (void)menu; (void)item; (void)art; return (enum list_pane_kind)0; }
static inline bool fruit_menu_describe(const struct menu_item_ex *item,
                                       enum list_row_kind *kind,
                                       const char **value)
{ (void)item; (void)kind; (void)value; return false; }
static inline bool fruit_menu_step(const struct menu_item_ex *item)
{ (void)item; return false; }
static inline int fruit_brightness_screen(void) { return 0; }
static inline int fruit_volume_screen(void) { return 0; }
static inline int fruit_sleep_now(void) { return 0; }

#endif
