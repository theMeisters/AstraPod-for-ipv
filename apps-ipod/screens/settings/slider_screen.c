/***************************************************************************
 * GNU General Public License (version 2+)
 *
 * Full-screen horizontal Brightness and Volume slider screens (iPod Classic
 * style, themed for Scrim).
 ****************************************************************************/
#include <stdbool.h>
#include <stdint.h>
#include "config.h"
#include "kernel.h"
#include "lcd.h"
#include "lang.h"
#include "sound.h"
#include "backlight.h"
#include "draw/color.h"
#include "draw/viewport.h"
#include "input/action.h"
#include "metadata/album_palette.h"
#include "settings/settings.h"
#include "system/app_util.h"
#include "system/volume.h"
#include "ui/frame.h"
#include "ui/native_theme.h"
#include "ui/native_theme_runtime.h"
#include "ui/scene.h"
#include "ui/statusbar.h"
#include "widgets/menu.h"
#include "screens/fruit_menu.h"

/* Draw a crisp stock-iPod-style sun glyph centred at (cx, cy). */
static void draw_sun_glyph_col(int cx, int cy, bool bright, unsigned col)
{
    lcd_set_drawmode(DRMODE_FG);
    lcd_set_foreground(col);
    int r = bright ? 4 : 3;
    lcd_fillrect(cx - r + 1, cy - r, 2 * r - 1, 2 * r + 1);
    lcd_fillrect(cx - r, cy - r + 1, 2 * r + 1, 2 * r - 1);
    if (bright)
    {
        int d1 = r + 2, d2 = r + 4;
        lcd_vline(cx, cy - d2, cy - d1);
        lcd_vline(cx, cy + d1, cy + d2);
        lcd_hline(cx - d2, cx - d1, cy);
        lcd_hline(cx + d1, cx + d2, cy);
        for (int k = 0; k < 2; k++)
        {
            int o = r + 1 + k;
            lcd_drawpixel(cx - o, cy - o);
            lcd_drawpixel(cx + o, cy - o);
            lcd_drawpixel(cx - o, cy + o);
            lcd_drawpixel(cx + o, cy + o);
        }
    }
    else
    {
        int d = r + 2;
        lcd_drawpixel(cx, cy - d);
        lcd_drawpixel(cx, cy + d);
        lcd_drawpixel(cx - d, cy);
        lcd_drawpixel(cx + d, cy);
        lcd_drawpixel(cx - d + 1, cy - d + 1);
        lcd_drawpixel(cx + d - 1, cy - d + 1);
        lcd_drawpixel(cx - d + 1, cy + d - 1);
        lcd_drawpixel(cx + d - 1, cy + d - 1);
    }
}

static unsigned rgb24_to_565(uint32_t rgb)
{
    return LCD_RGBPACK((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
}

static void draw_speaker_glyph_col(int cx, int cy, bool loud, unsigned col)
{
    lcd_set_foreground(col);
    /* Speaker body + cone */
    lcd_fillrect(cx - 5, cy - 2, 3, 5);
    lcd_vline(cx - 2, cy - 3, cy + 3);
    lcd_vline(cx - 1, cy - 4, cy + 4);
    lcd_vline(cx,     cy - 5, cy + 5);
    if (loud)
    {
        /* Two sound waves */
        lcd_vline(cx + 3, cy - 2, cy + 2);
        lcd_drawpixel(cx + 2, cy - 3);
        lcd_drawpixel(cx + 2, cy + 3);
        lcd_vline(cx + 6, cy - 4, cy + 4);
        lcd_drawpixel(cx + 5, cy - 5);
        lcd_drawpixel(cx + 5, cy + 5);
    }
}

static void paint_slider(int val, int min_v, int max_v, bool is_volume)
{
    struct viewport vp;
    viewport_set_defaults(&vp, SCREEN_MAIN);
    int top_y = vp.y;
    int body_h = MAX(1, LCD_HEIGHT - top_y);
    struct viewport *prev = lcd_set_viewport(NULL);
    lcd_set_drawmode(DRMODE_SOLID);

    int bar_w = 216;
    int bar_h = 28;
    int bar_x = (LCD_WIDTH - bar_w) / 2;
    int bar_y = top_y + (body_h - bar_h) / 2;
    int span = MAX(1, max_v - min_v);
    int filled = (val - min_v) * bar_w / span;
    if (filled < 0) filled = 0;
    if (filled > bar_w) filled = bar_w;
    int cy = bar_y + bar_h / 2;

    struct ui_theme theme;
    struct ui_album_palette palette;
    ui_theme_snapshot(&theme);
    album_palette_snapshot(&palette);

    unsigned bg = rgb24_to_565(ui_theme_color(&theme, UI_COLOR_BACKGROUND, &palette));
    unsigned accent = rgb24_to_565(ui_theme_color(&theme, UI_COLOR_ACCENT, &palette));
    unsigned fg = rgb24_to_565(ui_theme_color(&theme, UI_COLOR_FOREGROUND, &palette));
    unsigned muted = rgb24_to_565(ui_theme_color(&theme, UI_COLOR_MUTED, &palette));

    lcd_set_foreground(bg);
    lcd_fillrect(0, top_y, LCD_WIDTH, body_h);

    /* Scrim themed horizontal bar */
    int track_h = 18;
    int track_y = cy - track_h / 2;
    unsigned border = color_blend(bg, fg, 95);
    unsigned track_top = color_blend(bg, LCD_BLACK, 110);
    unsigned track_bot = color_blend(bg, fg, 35);
    lcd_set_foreground(border);
    lcd_drawrect(bar_x - 1, track_y - 1, bar_w + 2, track_h + 2);
    for (int row = 0; row < track_h; row++)
    {
        unsigned a = (unsigned)(row * 255 / MAX(1, track_h - 1));
        lcd_set_foreground(color_blend(track_top, track_bot, a));
        lcd_hline(bar_x, bar_x + bar_w - 1, track_y + row);
    }
    if (filled > 0)
    {
        unsigned fill_hi = color_blend(accent, LCD_WHITE, 70);
        unsigned fill_lo = color_blend(accent, bg, 55);
        for (int row = 0; row < track_h; row++)
        {
            unsigned a = (unsigned)(row * 255 / MAX(1, track_h - 1));
            lcd_set_foreground(color_blend(fill_hi, fill_lo, a));
            lcd_hline(bar_x, bar_x + filled - 1, track_y + row);
        }
    }
    if (is_volume)
    {
        draw_speaker_glyph_col(bar_x - 20, cy, false, muted);
        draw_speaker_glyph_col(bar_x + bar_w + 20, cy, true, fg);
    }
    else
    {
        draw_sun_glyph_col(bar_x - 20, cy, false, muted);
        draw_sun_glyph_col(bar_x + bar_w + 20, cy, true, fg);
    }

    lcd_set_viewport(prev);
    sb_update(SCREEN_MAIN, true);
    ui_mark_dirty(SCREEN_MAIN);
    ui_flush_dirty();
}

int fruit_brightness_screen(void)
{
    int val = global_settings.brightness;
    int min_v = MIN_BRIGHTNESS_SETTING;
    int max_v = MAX_BRIGHTNESS_SETTING;
    if (val < min_v) val = min_v;
    if (val > max_v) val = max_v;

    char prev_title[MAX_PATH];
    enum themable_icons prev_icon = Icon_NOICON;
    bool had_title = sb_get_persistent_title(SCREEN_MAIN, prev_title,
                                             sizeof(prev_title), &prev_icon);
    sb_set_persistent_title(str(LANG_BRIGHTNESS), Icon_NOICON, SCREEN_MAIN);

    bool prev_menu_back = action_set_menu_back(true);
    struct ui_scene scene = {0};
    ui_scene_open_page(&scene, "stock-brightness-push");
    paint_slider(val, min_v, max_v, false);

    int ret = 0;
    bool done = false;
    bool changed = false;
    while (!done)
    {
        int action = get_action(CONTEXT_SETTINGS, lcd_active() ? HZ : TIMEOUT_BLOCK);
        switch (action)
        {
            case ACTION_SETTINGS_INC:
            case ACTION_SETTINGS_INCREPEAT:
            case ACTION_SETTINGS_INCBIGSTEP:
            case ACTION_STD_NEXT:
            case ACTION_STD_NEXTREPEAT:
                if (val < max_v)
                {
                    val++;
                    global_settings.brightness = val;
                    backlight_set_brightness(val);
                    changed = true;
                    paint_slider(val, min_v, max_v, false);
                }
                break;
            case ACTION_SETTINGS_DEC:
            case ACTION_SETTINGS_DECREPEAT:
            case ACTION_SETTINGS_DECBIGSTEP:
            case ACTION_STD_PREV:
            case ACTION_STD_PREVREPEAT:
                if (val > min_v)
                {
                    val--;
                    global_settings.brightness = val;
                    backlight_set_brightness(val);
                    changed = true;
                    paint_slider(val, min_v, max_v, false);
                }
                break;
            case ACTION_STD_OK:
            case ACTION_STD_CANCEL:
            case ACTION_STD_MENU:
                if (changed)
                    settings_save();
                done = true;
                break;
            case ACTION_REDRAW:
                paint_slider(val, min_v, max_v, false);
                break;
            case ACTION_NONE:
                if (lcd_active())
                {
                    sb_update(SCREEN_MAIN, false);
                    ui_flush_dirty();
                }
                break;
            default:
                if (default_event_handler(action) == SYS_USB_CONNECTED)
                {
                    if (changed)
                        settings_save();
                    ret = MENU_ATTACHED_USB;
                    done = true;
                }
                break;
        }
    }

    sb_set_persistent_title(had_title ? prev_title : NULL, prev_icon, SCREEN_MAIN);
    ui_scene_close_modal(&scene, ret != MENU_ATTACHED_USB, "stock-brightness-pop");
    action_set_menu_back(prev_menu_back);
    return ret;
}

int fruit_volume_screen(void)
{
    int min_v = sound_min(SOUND_VOLUME);
    int max_v = MIN(sound_max(SOUND_VOLUME), global_settings.volume_limit);
    if (max_v < min_v) max_v = min_v;
    int step = MAX(1, sound_steps(SOUND_VOLUME));
    int val = global_status.volume;
    if (val < min_v) val = min_v;
    if (val > max_v) val = max_v;

    char prev_title[MAX_PATH];
    enum themable_icons prev_icon = Icon_NOICON;
    bool had_title = sb_get_persistent_title(SCREEN_MAIN, prev_title,
                                             sizeof(prev_title), &prev_icon);
    sb_set_persistent_title(str(LANG_VOLUME), Icon_NOICON, SCREEN_MAIN);

    bool prev_menu_back = action_set_menu_back(true);
    struct ui_scene scene = {0};
    ui_scene_open_page(&scene, "stock-volume-push");
    paint_slider(val, min_v, max_v, true);

    int ret = 0;
    bool done = false;
    bool changed = false;
    while (!done)
    {
        int action = get_action(CONTEXT_SETTINGS, lcd_active() ? HZ : TIMEOUT_BLOCK);
        switch (action)
        {
            case ACTION_SETTINGS_INC:
            case ACTION_SETTINGS_INCREPEAT:
            case ACTION_SETTINGS_INCBIGSTEP:
            case ACTION_STD_NEXT:
            case ACTION_STD_NEXTREPEAT:
                if (val < max_v)
                {
                    val = MIN(max_v, val + step);
                    global_status.volume = val;
                    setvol();
                    changed = true;
                    paint_slider(val, min_v, max_v, true);
                }
                break;
            case ACTION_SETTINGS_DEC:
            case ACTION_SETTINGS_DECREPEAT:
            case ACTION_SETTINGS_DECBIGSTEP:
            case ACTION_STD_PREV:
            case ACTION_STD_PREVREPEAT:
                if (val > min_v)
                {
                    val = MAX(min_v, val - step);
                    global_status.volume = val;
                    setvol();
                    changed = true;
                    paint_slider(val, min_v, max_v, true);
                }
                break;
            case ACTION_STD_OK:
            case ACTION_STD_CANCEL:
            case ACTION_STD_MENU:
                if (changed)
                {
                    global_status.last_volume_change = 0;
                    status_save(true);
                }
                done = true;
                break;
            case ACTION_REDRAW:
                paint_slider(val, min_v, max_v, true);
                break;
            case ACTION_NONE:
                if (lcd_active())
                {
                    sb_update(SCREEN_MAIN, false);
                    ui_flush_dirty();
                }
                break;
            default:
                if (default_event_handler(action) == SYS_USB_CONNECTED)
                {
                    if (changed)
                    {
                        global_status.last_volume_change = 0;
                        status_save(true);
                    }
                    ret = MENU_ATTACHED_USB;
                    done = true;
                }
                break;
        }
    }

    global_status.last_volume_change = 0;
    sb_set_persistent_title(had_title ? prev_title : NULL, prev_icon, SCREEN_MAIN);
    ui_scene_close_modal(&scene, ret != MENU_ATTACHED_USB, "stock-volume-pop");
    action_set_menu_back(prev_menu_back);
    return ret;
}
