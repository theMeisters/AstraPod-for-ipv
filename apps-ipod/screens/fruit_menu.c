/***************************************************************************
 * GNU General Public License (version 2+)
 *
 * Fruit Company's menu tree: the stock iPod Classic 1.1.2 main menu, Music,
 * Videos, Photos, Extras and Settings, each row backed by the AstraPod screen
 * or setting that does the same job. AstraPod's own Settings tree is
 * Settings > Advanced Settings, and its System menu is in Extras.
 *
 * A row deeper than the main menu runs its screen from inside the menu, so
 * that leaving the screen, by Menu as much as by Back, comes back to the row
 * it was opened from, as on the stock firmware; root_menu_run_screen() keeps
 * the main menu's bookkeeping for it.
 *
 * Parts: the leaves, Music, Videos, Photos, Extras, Settings with its two
 * checklists, the main menu, the pane.
 ****************************************************************************/

#include <stdbool.h>
#include <string.h>
#include "string-extra.h"
#include "config.h"
#include "lang.h"
#include "kernel.h"
#include "audio.h"
#include "sound.h"
#include "playlist/playlist.h"
#include "settings/settings.h"
#include "input/action.h"
#include "widgets/menu.h"
#include "widgets/list.h"
#include "widgets/splash.h"
#include "root_menu.h"
#include "database/tagcache.h"
#include "screens/browse/app_list.h"
#include "ui/menu_pane.h"
#include "screens/browse/browser_db.h"
#include "screens/settings/exported_settings.h"
#include "screens/settings/sound_settings.h"
#include "screens/system/fruit_about.h"
#include "widgets/option_select.h"
#include "system/volume.h"
#include "widgets/yesno.h"
#include "ui/native_theme.h"
#include "ui/native_theme_runtime.h"
#include "metadata/album_palette.h"
#include "draw/color.h"
#include "ui/stock_art_ids.h"
#include "ui/theme_art.h"
#include "ui/statusbar.h"
#include "ui/frame.h"
#include "draw/viewport.h"
#include "backlight.h"
#include "power.h"
#include "powermgmt.h"
#include "lcd.h"
#include "system/shutdown.h"
#include "speech/language.h"
#include "fruit_menu.h"
#include "ui/scene.h"

bool fruit_menu_active(void)
{
    return ui_theme_style(UI_STYLE_MENU_TREE) == UI_MENU_TREE_STOCK;
}

/* A screen run from a row: 0 stays in the menu, anything else leaves it. */
static int run(int screen)
{
    return root_menu_run_screen(screen);
}

/* A stock row whose stock screen AstraPod has nothing behind */
static int not_available(void)
{
    splash(HZ * 2, ID2P(LANG_FRUIT_NOT_AVAILABLE));
    return 0;
}

/* A stock list AstraPod keeps nothing for: Select does nothing, as on an
 * empty stock list. */
static int empty(void)
{
    return 0;
}

/** Leaves **/

/* A tagnavi.config label as its row shows it: the browser names a row in the
 * current language wherever its English label is a lang string, so a row is
 * found by this rather than by the English. */
static const char *row_label(const char *english)
{
    int id = lang_english_to_id(english);
    return id >= 0 ? (const char *)str(id) : english;
}

/* A row of the Music menu tagnavi.config names `label`. Customised away, the
 * Music menu opens in its place. */
static int library_row(const char *label)
{
    const unsigned char *name;
    label = row_label(label);
    for (int slot = 0; slot < TAGNAVI_MAIN_MENU_SLOTS; slot++)
        if (browser_db_get_main_menu_row(slot, &name) &&
            !strcmp((const char *)P2STR((unsigned char *)name), label))
            return run(GO_TO_TAGNAVI_FIRST + slot);
    return run(GO_TO_DBBROWSER);
}

static int cover_flow(void)   { return run(GO_TO_ALBUM_COVERS); }
static int playlists(void)    { return run(GO_TO_PLAYLISTS_SCREEN); }
static int artists(void)      { return library_row("Artist"); }
static int albums(void)       { return library_row("Album"); }
static int genres(void)       { return library_row("Genre"); }
static int composers(void)    { return library_row("Composer"); }
static int songs(void)
{
    return root_menu_library_row("track", row_label("Title"));
}
static int now_playing(void)  { return run(GO_TO_WPS); }

static int files(void)        { return run(GO_TO_FILEBROWSER); }
static int playback_report(void) { return run(GO_TO_SPUN); }

/* Immediate stock Apple iPod Sleep: pause and power down cleanly without any
 * submenu. When on external charger, pause playback and turn off backlight. */
int fruit_sleep_now(void)
{
#if CONFIG_CHARGING && !defined(HAVE_POWEROFF_WHILE_CHARGING)
    if (charger_inserted())
    {
        if (audio_status() & AUDIO_STATUS_PLAY)
            audio_pause();
        backlight_off();
        return 0;
    }
#endif
    sys_poweroff();
    return 0;
}

static int sleep_timer(void)
{
    return fruit_sleep_now();
}

/* Not static in their files */
int time_screen(void *ignored);

/* A row of a menu: name, what it runs, and the callback that hides it. */
#define ROW(name, lang, func, cb) \
    MENUITEM_FUNCTION(name, MENU_FUNC_CHECK_RETVAL, ID2P(lang), func, cb, \
                      Icon_NOICON)
#define MENU(name, lang, cb, rows) \
    static const struct menu_callback_with_desc name##_desc = { \
        cb, ID2P(lang), Icon_NOICON }; \
    static const struct menu_item_ex name = { \
        MT_MENU | MENU_HAS_DESC | MENU_ITEM_COUNT(ARRAYLEN(rows)), \
        { (void *)rows }, { .callback_and_desc = &name##_desc } }

/* One row of a Main Menu or Music Menu checklist, in stock order */
struct check_row {
    int16_t lang;
    bool indent;
};

/* Which bit of a checklist's mask turns `item` on, or -1 */
struct row_bit {
    const struct menu_item_ex *item;
    int8_t bit;
};

static int bit_of(const struct row_bit *rows, int count,
                  const struct menu_item_ex *item)
{
    for (int i = 0; i < count; i++)
        if (rows[i].item == item)
            return rows[i].bit;
    return -1;
}

/** Music **/

enum {
    MUSIC_COVER_FLOW, MUSIC_PLAYLISTS, MUSIC_ARTISTS, MUSIC_ALBUMS,
    MUSIC_COMPILATIONS, MUSIC_SONGS, MUSIC_RADIO, MUSIC_GENRES,
    MUSIC_COMPOSERS, MUSIC_ROWS
};

static const struct check_row music_checks[MUSIC_ROWS] = {
    { LANG_COVER_FLOW_TITLE, false }, { LANG_PLAYLISTS, false },
    { LANG_ARTISTS, false }, { LANG_ALBUMS, false },
    { LANG_FRUIT_COMPILATIONS, false }, { LANG_FRUIT_SONGS, false },
    { LANG_FRUIT_RADIO, false }, { LANG_FRUIT_GENRES, false },
    { LANG_FRUIT_COMPOSERS, false },
};

static int music_callback(int action, const struct menu_item_ex *this_item,
                          struct gui_synclist *this_list);

ROW(music_cover_flow, LANG_COVER_FLOW_TITLE, cover_flow, music_callback);
ROW(music_playlists, LANG_PLAYLISTS, playlists, music_callback);
ROW(music_artists, LANG_ARTISTS, artists, music_callback);
ROW(music_albums, LANG_ALBUMS, albums, music_callback);
ROW(music_compilations, LANG_FRUIT_COMPILATIONS, empty, music_callback);
ROW(music_songs, LANG_FRUIT_SONGS, songs, music_callback);
ROW(music_genres, LANG_FRUIT_GENRES, genres, music_callback);
ROW(music_composers, LANG_FRUIT_COMPOSERS, composers, music_callback);

/* Radio has no row: stock shows it only with the radio remote attached. */
static const struct row_bit music_bits[] = {
    { &music_cover_flow, MUSIC_COVER_FLOW }, { &music_playlists, MUSIC_PLAYLISTS },
    { &music_artists, MUSIC_ARTISTS }, { &music_albums, MUSIC_ALBUMS },
    { &music_compilations, MUSIC_COMPILATIONS }, { &music_songs, MUSIC_SONGS },
    { &music_genres, MUSIC_GENRES }, { &music_composers, MUSIC_COMPOSERS },
};

static int music_callback(int action, const struct menu_item_ex *this_item,
                          struct gui_synclist *this_list)
{
    (void)this_list;
    if (action == ACTION_REQUEST_MENUITEM)
    {
        int bit = bit_of(music_bits, ARRAYLEN(music_bits), this_item);
        if (bit >= 0 && !(global_settings.fruit_music_menu & (1u << bit)))
            return ACTION_EXIT_MENUITEM;
    }
    return action;
}

static const struct menu_item_ex *const music_rows[] = {
    &music_cover_flow, &music_playlists, &music_artists, &music_albums,
    &music_compilations, &music_songs, &music_genres, &music_composers,
};

static int home_callback(int action, const struct menu_item_ex *this_item,
                         struct gui_synclist *this_list);

MENU(music_menu_fruit, LANG_MUSIC_BROWSER, home_callback, music_rows);

/* Not static in main_menu.c: AstraPod's System menu */
extern const struct menu_item_ex info_menu;

/** Settings **/

static int show_about(void)
{
    int ret = fruit_about_screen();
    return ret == GO_TO_ROOT ? MENU_ATTACHED_USB : ret;
}

static int volume_limit(void)
{
    option_screen(volume_limit_setting(), NULL, false,
                  ID2P(LANG_FRUIT_VOLUME_LIMIT));
    setvol();
    return 0;
}

/* Stock iPod Video 5.5G Backlight Timer presets */
static const struct {
    int seconds;
    const char *label;
} bl_presets[] = {
    { -1, "Off" },
    {  2, "2 Seconds" },
    {  5, "5 Seconds" },
    { 10, "10 Seconds" },
    { 15, "15 Seconds" },
    { 20, "20 Seconds" },
    {  0, "Always On" },
};

static const char *bl_preset_name(int item, void *data, char *buf, size_t len)
{
    (void)data; (void)buf; (void)len;
    return (unsigned)item < ARRAYLEN(bl_presets) ? bl_presets[item].label : "";
}

static const char *bl_preset_value(int item, void *data, char *buf, size_t len)
{
    (void)data; (void)buf; (void)len;
    return (unsigned)item < ARRAYLEN(bl_presets) &&
           global_settings.backlight_timeout == bl_presets[item].seconds
           ? "\xe2\x9c\x93" : NULL;
}

static enum list_row_kind bl_preset_kind(int item, void *data)
{
    (void)item; (void)data;
    return LIST_ROW_SETTING;
}

static int bl_preset_action(int action, struct gui_synclist *lists)
{
    if (action == ACTION_STD_OK)
    {
        int sel = gui_synclist_get_sel_pos(lists);
        if ((unsigned)sel < ARRAYLEN(bl_presets))
        {
            global_settings.backlight_timeout = bl_presets[sel].seconds;
            backlight_set_timeout(global_settings.backlight_timeout);
            settings_save();
        }
        return ACTION_STD_CANCEL;
    }
    return action;
}

static int backlight(void)
{
    struct simplelist_info info;
    simplelist_info_init(&info, str(LANG_BACKLIGHT), ARRAYLEN(bl_presets), NULL);
    info.get_name = bl_preset_name;
    info.get_value = bl_preset_value;
    info.get_kind = bl_preset_kind;
    info.action_callback = bl_preset_action;
    for (unsigned i = 0; i < ARRAYLEN(bl_presets); i++)
        if (global_settings.backlight_timeout == bl_presets[i].seconds)
        {
            info.selection = i;
            break;
        }
    bool previous = action_set_menu_back(true);
    struct ui_scene scene = {0};
    ui_scene_open_page(&scene, "stock-backlight-push");
    bool usb = simplelist_show_list(&info);
    ui_scene_close_modal(&scene, !usb, "stock-backlight-pop");
    action_set_menu_back(previous);
    return usb ? MENU_ATTACHED_USB : 0;
}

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

/* Full-screen horizontal Brightness / Volume slider: stock white iPod style
 * in Fruit Company, fixed solid dark gray with adaptive accent fill in Scrim. */
static void paint_stock_slider(int val, int min_v, int max_v, bool is_volume)
{
    struct viewport vp;
    viewport_set_defaults(&vp, SCREEN_MAIN);
    int top_y = vp.y;
    int body_h = MAX(1, LCD_HEIGHT - top_y);
    bool stock = fruit_menu_active();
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

    if (stock)
    {
        lcd_set_foreground(LCD_WHITE);
        lcd_fillrect(0, top_y, LCD_WIDTH, body_h);

        struct ui_rect clip = { bar_x, bar_y, bar_w, bar_h };
        if (filled > 0)
            ui_art_tile(STOCK_ART_NOWPLAYING_PROGRESSBAR_ACTIVE_FILL,
                        bar_x, bar_y, filled, false, clip);
        if (filled < bar_w)
            ui_art_tile(STOCK_ART_NOWPLAYING_PROGRESSBAR_ACTIVE_BACKGROUND,
                        bar_x + filled, bar_y, bar_w - filled, true, clip);

        if (is_volume)
        {
            draw_speaker_glyph_col(bar_x - 20, cy, false, LCD_RGBPACK(150, 156, 164));
            draw_speaker_glyph_col(bar_x + bar_w + 20, cy, true, LCD_RGBPACK(58, 62, 68));
        }
        else
        {
            draw_sun_glyph_col(bar_x - 20, cy, false, LCD_RGBPACK(150, 156, 164));
            draw_sun_glyph_col(bar_x + bar_w + 20, cy, true, LCD_RGBPACK(58, 62, 68));
        }
    }
    else
    {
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
    paint_stock_slider(val, min_v, max_v, false);

    int ret = 0;
    bool done = false;
    while (!done)
    {
        int action = get_action(CONTEXT_SETTINGS, HZ);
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
                    paint_stock_slider(val, min_v, max_v, false);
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
                    paint_stock_slider(val, min_v, max_v, false);
                }
                break;
            case ACTION_STD_OK:
            case ACTION_STD_CANCEL:
            case ACTION_STD_MENU:
                settings_save();
                done = true;
                break;
            case ACTION_REDRAW:
                paint_stock_slider(val, min_v, max_v, false);
                break;
            case ACTION_NONE:
                sb_update(SCREEN_MAIN, false);
                ui_flush_dirty();
                break;
            default:
                if (default_event_handler(action) == SYS_USB_CONNECTED)
                {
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
    int max_v = MIN(global_settings.volume_limit, sound_max(SOUND_VOLUME));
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
    paint_stock_slider(val, min_v, max_v, true);

    int ret = 0;
    bool done = false;
    while (!done)
    {
        int action = get_action(CONTEXT_SETTINGS, HZ);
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
                    sound_set_volume(val);
                    paint_stock_slider(val, min_v, max_v, true);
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
                    sound_set_volume(val);
                    paint_stock_slider(val, min_v, max_v, true);
                }
                break;
            case ACTION_STD_OK:
            case ACTION_STD_CANCEL:
            case ACTION_STD_MENU:
                global_status.last_volume_change = 0;
                status_save(true);
                done = true;
                break;
            case ACTION_REDRAW:
                paint_stock_slider(val, min_v, max_v, true);
                break;
            case ACTION_NONE:
                sb_update(SCREEN_MAIN, false);
                ui_flush_dirty();
                break;
            default:
                if (default_event_handler(action) == SYS_USB_CONNECTED)
                {
                    global_status.last_volume_change = 0;
                    status_save(true);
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

static int brightness(void)
{
    return fruit_brightness_screen();
}

/* Leaving a screen for Home, as AstraPod's Menu does, is back to the row
 * here, as stock's Menu is. */
static int set_date_time(void)
{
    int ret = time_screen(NULL);
    return ret == MENU_ATTACHED_USB ? ret : 0;
}

/* AstraPod's own Settings tree */
static int advanced_settings(void)
{
    unsigned gen = ui_theme_generation();
    int ret = run(GO_TO_MAINMENU);
    if (ui_theme_generation() != gen)
        return GO_TO_ROOT;
    return ret;
}

static int legal(void)
{
    main_menu_show_license();
    return 0;
}

static int reset(void)
{
    return main_menu_reset_settings() ? MENU_ATTACHED_USB : 0;
}

static int language(void)
{
    static struct browse_folder_info langs = { LANG_DIR, SHOW_LNG };
    browse_folder(&langs);
    return 0;
}

/* A checklist, bit n of `*mask` its row n, and a last row Reset Menu that
 * puts `*mask` back to `defaults` */
struct checklist {
    const struct check_row *rows;
    int count;
    int *mask;
    int defaults;
    int question;
};

static const char *checklist_name(int item, void *data, char *buf, size_t len)
{
    struct checklist *list = data;
    if (item >= list->count)
        return str(LANG_FRUIT_RESET_MENU);
    if (!list->rows[item].indent)
        return str(list->rows[item].lang);
    snprintf(buf, len, "  %s", str(list->rows[item].lang));
    return buf;
}

static const char *checklist_value(int item, void *data, char *buf,
                                   size_t len)
{
    struct checklist *list = data;
    (void)buf;
    (void)len;
    return item < list->count && (*list->mask & (1u << item)) ?
           "\xe2\x9c\x93" : NULL;
}

/* A ticked row shows its tick as a value; Reset Menu opens a question */
static enum list_row_kind checklist_kind(int item, void *data)
{
    struct checklist *list = data;
    return item < list->count ? LIST_ROW_SETTING : LIST_ROW_MENU;
}

static int checklist_action(int action, struct gui_synclist *lists)
{
    struct checklist *list = lists->data;
    if (action != ACTION_STD_OK)
        return action;
    int sel = gui_synclist_get_sel_pos(lists);
    if (sel < list->count)
        *list->mask ^= 1u << sel;
    else
    {
        const char *lines[] = { ID2P(list->question),
                                ID2P(LANG_FRUIT_RESET_MENU_DETAIL) };
        const struct text_message message = { lines, 2 };
        if (gui_syncyesno_run(&message, NULL, NULL) == YESNO_YES)
            *list->mask = list->defaults;
    }
    settings_save();
    return ACTION_REDRAW;
}

static int checklist_show(int title, struct checklist *list)
{
    struct simplelist_info info;
    simplelist_info_init(&info, str(title), list->count + 1, list);
    info.get_name = checklist_name;
    info.get_value = checklist_value;
    info.get_kind = checklist_kind;
    info.action_callback = checklist_action;
    /* Menu goes back to Settings, as everywhere in the stock tree */
    bool previous = action_set_menu_back(true);
    struct ui_scene scene = {0};
    ui_scene_open_page(&scene, "stock-checklist-push");
    bool usb = simplelist_show_list(&info);
    ui_scene_close_modal(&scene, !usb, "stock-checklist-pop");
    action_set_menu_back(previous);
    return 0;
}

static int main_menu_rows(void);

static int music_menu_rows(void)
{
    struct checklist list = {
        music_checks, MUSIC_ROWS, &global_settings.fruit_music_menu,
        find_setting(&global_settings.fruit_music_menu)->default_val.int_,
        LANG_FRUIT_RESET_MUSIC_MENU };
    return checklist_show(LANG_FRUIT_MUSIC_MENU, &list);
}

/* Stock's names for settings AstraPod's own rows name otherwise: each the
 * same setting as AstraPod's row for it. */
MENUITEM_SETTING_W_LABEL(shuffle_row, &global_settings.shuffle_mode,
                         ID2P(LANG_SHUFFLE), NULL);
MENUITEM_SETTING_W_LABEL(repeat_row, &global_settings.repeat_mode,
                         ID2P(LANG_REPEAT), NULL);
MENUITEM_SETTING(clicker_speaker_row, &global_settings.keyclick_hardware, NULL);
MENUITEM_SETTING(clicker_headphone_row, &global_settings.keyclick, NULL);
static const struct menu_item_ex *const clicker_rows[] = {
    &clicker_speaker_row, &clicker_headphone_row,
};
MENU(clicker_menu, LANG_FRUIT_CLICKER, NULL, clicker_rows);
MENUITEM_SETTING_W_LABEL(clock_24_row, &global_settings.timeformat,
                         ID2P(LANG_FRUIT_24_HOUR_CLOCK), NULL);
MENUITEM_SETTING_W_LABEL(time_in_title_row, &global_settings.time_in_title,
                         ID2P(LANG_FRUIT_TIME_IN_TITLE), NULL);

ROW(date_row, LANG_FRUIT_DATE, set_date_time, NULL);
ROW(time_row, LANG_FRUIT_TIME, set_date_time, NULL);
ROW(time_zone_row, LANG_FRUIT_TIME_ZONE, not_available, NULL);

static const struct menu_item_ex *const date_time_rows[] = {
    &date_row, &time_row, &time_zone_row, &clock_24_row, &time_in_title_row,
};

MENU(date_time_menu, LANG_FRUIT_DATE_TIME, NULL, date_time_rows);

ROW(about_row, LANG_ABOUT, show_about, NULL);
ROW(main_menu_row, LANG_MAIN_MENU, main_menu_rows, NULL);
ROW(music_menu_row, LANG_FRUIT_MUSIC_MENU, music_menu_rows, NULL);
ROW(volume_limit_row, LANG_FRUIT_VOLUME_LIMIT, volume_limit, NULL);
ROW(backlight_row, LANG_BACKLIGHT, backlight, NULL);
ROW(brightness_row, LANG_BRIGHTNESS, brightness, NULL);
ROW(language_row, LANG_LANGUAGE, language, NULL);
ROW(legal_row, LANG_FRUIT_LEGAL, legal, NULL);
ROW(reset_row, LANG_RESET, reset, NULL);
ROW(settings_files_row, LANG_DIR_BROWSER, files, NULL);
ROW(advanced_row, LANG_FRUIT_ADVANCED_SETTINGS, advanced_settings, NULL);

static const struct menu_item_ex *const settings_rows[] = {
    &about_row, &shuffle_row, &repeat_row, &main_menu_row, &music_menu_row,
    &volume_limit_row, &backlight_row, &brightness_row,
    &clicker_menu, &date_time_menu,
    &language_row, &legal_row, &reset_row,
    &info_menu, &advanced_row,
};

MENU(settings_menu, LANG_SETTINGS, NULL, settings_rows);

/* Sets a bool or choice setting to `value` and runs its callback, as its
 * picker does when the value changes */
static void set_value(const void *variable, int value)
{
    const struct settings_list *setting = find_setting(variable);
    if (value == option_value_as_int(setting))
        return;
    if ((setting->flags & F_T_MASK) == F_T_BOOL)
    {
        *(bool *)setting->setting = value;
        if (setting->bool_setting->option_callback)
            setting->bool_setting->option_callback(value);
    }
    else
    {
        *(int *)setting->setting = value;
        if (setting->choice_setting->option_callback)
            setting->choice_setting->option_callback(value);
    }
    settings_save();
}

/* Stock's in-place rows. The word `item` shows for its value, or -1 for a
 * row of any other kind; with `step`, Select's next value in stock's order
 * is set first. A value stock has no word for, set in Advanced Settings,
 * shows AstraPod's and steps to the first of stock's. */
static int in_place(const struct menu_item_ex *item, bool step)
{
    struct user_settings *g = &global_settings;
    if (item == &shuffle_row)
    {
        static const int labels[] = {
            [SHUFFLE_OFF] = LANG_OFF,
            [SHUFFLE_SONGS] = LANG_FRUIT_SONGS,
            [SHUFFLE_ALBUMS] = LANG_ALBUMS,
        };
        if (step)
            set_value(&g->shuffle_mode,
                      (g->shuffle_mode + 1) % NUM_SHUFFLE_MODES);
        return labels[g->shuffle_mode];
    }
    if (item == &repeat_row)
    {
        if (step)
            set_value(&g->repeat_mode, g->repeat_mode == REPEAT_OFF ?
                      REPEAT_ONE : g->repeat_mode == REPEAT_ONE ?
                      REPEAT_ALL : REPEAT_OFF);
        switch (g->repeat_mode)
        {
            case REPEAT_OFF: return LANG_OFF;
            case REPEAT_ONE: return LANG_REPEAT_ONE;
            case REPEAT_ALL: return LANG_ALL;
            case REPEAT_SHUFFLE: return LANG_SHUFFLE;
            default: return LANG_REPEAT_AB;
        }
    }
    if (item == &clicker_speaker_row)
    {
        if (step)
            set_value(&g->keyclick_hardware, !g->keyclick_hardware);
        return g->keyclick_hardware ? LANG_ON : LANG_OFF;
    }
    if (item == &clicker_headphone_row)
    {
        if (step)
            set_value(&g->keyclick, g->keyclick ? 0 : 2);
        return g->keyclick ? LANG_ON : LANG_OFF;
    }
    if (item == &clock_24_row)
    {
        /* timeformat 0 is the 24-hour clock */
        if (step)
            set_value(&g->timeformat, !g->timeformat);
        return g->timeformat == 0 ? LANG_ON : LANG_OFF;
    }
    if (item == &time_in_title_row)
    {
        if (step)
            set_value(&g->time_in_title, !g->time_in_title);
        return g->time_in_title ? LANG_ON : LANG_OFF;
    }
    return -1;
}

bool fruit_menu_describe(const struct menu_item_ex *item,
                         enum list_row_kind *kind, const char **value)
{
    int word = in_place(item, false);
    if (word < 0)
        return false;
    *kind = LIST_ROW_SETTING;
    *value = str(word);
    return true;
}

bool fruit_menu_step(const struct menu_item_ex *item)
{
    return in_place(item, true) >= 0;
}

/** The main menu **/

static int shuffle_albums(void) { return run(GO_TO_RANDOM_ALBUM); }

enum {
    HOME_MUSIC, HOME_COVER_FLOW, HOME_PLAYLISTS, HOME_ARTISTS, HOME_ALBUMS,
    HOME_COMPILATIONS, HOME_SONGS, HOME_RADIO, HOME_GENRES, HOME_COMPOSERS,
    HOME_SLEEP, HOME_PLAYBACK_REPORT, HOME_SHUFFLE_ALBUMS, HOME_ROWS
};

/* Settings > Main Menu, as stock lists it: a row's sub-items indented */
static const struct check_row home_checks[HOME_ROWS] = {
    { LANG_MUSIC_BROWSER, false }, { LANG_COVER_FLOW_TITLE, true },
    { LANG_PLAYLISTS, true }, { LANG_ARTISTS, true }, { LANG_ALBUMS, true },
    { LANG_FRUIT_COMPILATIONS, true }, { LANG_FRUIT_SONGS, true },
    { LANG_FRUIT_RADIO, true }, { LANG_FRUIT_GENRES, true },
    { LANG_FRUIT_COMPOSERS, true },
    { LANG_FRUIT_SLEEP, false },
    { LANG_SPUN, false },
    { LANG_RANDOM_ALBUM, false },
};

static int main_menu_rows(void)
{
    struct checklist list = {
        home_checks, HOME_ROWS, &global_settings.fruit_main_menu,
        find_setting(&global_settings.fruit_main_menu)->default_val.int_,
        LANG_FRUIT_RESET_MAIN_MENU };
    return checklist_show(LANG_MAIN_MENU, &list);
}

/* The main menu's own copies of rows that Music also has:
 * a row's callback, which hides it, is the item's own. */
ROW(home_cover_flow, LANG_COVER_FLOW_TITLE, cover_flow, home_callback);
ROW(home_playlists, LANG_PLAYLISTS, playlists, home_callback);
ROW(home_artists, LANG_ARTISTS, artists, home_callback);
ROW(home_albums, LANG_ALBUMS, albums, home_callback);
ROW(home_compilations, LANG_FRUIT_COMPILATIONS, empty, home_callback);
ROW(home_songs, LANG_FRUIT_SONGS, songs, home_callback);
ROW(home_genres, LANG_FRUIT_GENRES, genres, home_callback);
ROW(home_composers, LANG_FRUIT_COMPOSERS, composers, home_callback);
ROW(home_sleep, LANG_FRUIT_SLEEP, sleep_timer, home_callback);
ROW(home_playback_report, LANG_SPUN, playback_report, home_callback);
ROW(home_shuffle_albums, LANG_RANDOM_ALBUM, shuffle_albums, home_callback);
ROW(home_now_playing, LANG_NOW_PLAYING, now_playing, home_callback);

static const struct row_bit home_bits[] = {
    { &music_menu_fruit, HOME_MUSIC }, { &home_cover_flow, HOME_COVER_FLOW },
    { &home_playlists, HOME_PLAYLISTS }, { &home_artists, HOME_ARTISTS },
    { &home_albums, HOME_ALBUMS }, { &home_compilations, HOME_COMPILATIONS },
    { &home_songs, HOME_SONGS }, { &home_genres, HOME_GENRES },
    { &home_composers, HOME_COMPOSERS },
    { &home_sleep, HOME_SLEEP },
    { &home_playback_report, HOME_PLAYBACK_REPORT },
    { &home_shuffle_albums, HOME_SHUFFLE_ALBUMS },
};

/* Hides the main menu's rows Settings > Main Menu turned off, and Now
 * Playing while nothing plays. */
static int home_callback(int action, const struct menu_item_ex *this_item,
                         struct gui_synclist *this_list)
{
    (void)this_list;
    if (action != ACTION_REQUEST_MENUITEM)
        return action;
    if (this_item == &home_now_playing)
        return audio_status() ? action : ACTION_EXIT_MENUITEM;
    int bit = bit_of(home_bits, ARRAYLEN(home_bits), this_item);
    if (bit >= 0 && !(global_settings.fruit_main_menu & (1u << bit)))
        return ACTION_EXIT_MENUITEM;
    return action;
}

/* The main menu in the order it shows its rows */
static const struct menu_item_ex *const home_rows[] = {
    &music_menu_fruit, &home_cover_flow, &home_playlists, &home_artists,
    &home_albums, &home_compilations, &home_songs, &home_genres,
    &home_composers,
    &settings_menu, &home_playback_report, &home_shuffle_albums,
    &home_now_playing, &home_sleep,
};

MENU(home_menu, LANG_ROCKBOX_TITLE, NULL, home_rows);

const struct menu_item_ex *fruit_menu_root(void)
{
    return &home_menu;
}

/** The pane **/

bool fruit_menu_owns(const struct menu_item_ex *menu)
{
    return menu == &home_menu || menu == &music_menu_fruit;
}

bool fruit_menu_is_stock(const struct menu_item_ex *menu)
{
    return fruit_menu_owns(menu) || menu == &settings_menu ||
           menu == &date_time_menu || menu == &clicker_menu;
}

enum list_pane_kind fruit_menu_item_pane(const struct menu_item_ex *menu,
                                         const struct menu_item_ex *item,
                                         int *art)
{
    (void)menu;
    *art = STOCK_ART_NO_CONTENT_MUSIC_PREVIEW;
    if (item == &settings_menu)
        return LIST_PANE_DEVICE;
    if (item == &home_now_playing)
        return LIST_PANE_PLAYING;
    /* Keep the album cover preview for Music, Playlists, Sleep, etc. */
    return LIST_PANE_ART;
}
