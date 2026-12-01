/* PodBox USB consent popup. GNU General Public License, version 2+.
 * Uses the shared popup frame over the current screen; playback stays live.
 * Under Fruit Company, renders a full-screen 2009 iPod Classic prompt
 * matching usb_stock.c's Connected screen. */
#include "config.h"
#include "usb.h"
#ifdef HAVE_USB_CONFIRM
#include "widgets/usb_confirm.h"
#include "plugins/rock_pitch.h"
#include "widgets/dialog.h"
#include "input/action.h"
#include "settings/settings.h"
#include "system/shutdown.h"
#include "screens/playback/wps.h"
#include "screens/playback/handoff.h"
#include "screens/playback/cider.h"
#include "screens/extras/extras_bar.h"
#include "ui/native_theme_runtime.h"
#include "ui/stock_art.h"
#include "ui/theme_art.h"
#include "ui/frame.h"
#include "ui/scene.h"
#include "core_alloc.h"
#include "lang.h"
#include "audio.h"
#include "backlight.h"
#include "button.h"
#include "font.h"
#include "lcd.h"
#include "draw/color.h"
#include "draw/round_rect.h"
#include "screens/fruit_menu.h"
#include <string.h>
#ifdef HAVE_USB_PODLINK
#include "screens/playback/handoff_sheet.h"
#endif

static const char *const lines[] = {
    "Computer connected",
    "SELECT  Connect",
    "MENU    Charge only",
};

static bool remote_choice(void)
{
    return handoff_capable() && !cider_active() &&
           (audio_status() & (AUDIO_STATUS_PLAY | AUDIO_STATUS_PAUSE)) == AUDIO_STATUS_PLAY;
}

static void confirm_measure(struct dialog *d, struct screen *s,
                            struct viewport *box, void *data)
{
    (void)data;
    struct dialog_insets in;
    dialog_get_insets(&d->style, &in);
    bool remote = false;
#ifdef HAVE_USB_PODLINK
    remote = remote_choice();
#endif

    int width = 0;
    for (unsigned i = 0; i < ARRAYLEN(lines); ++i)
    {
        int w;
        s->getstringsize(lines[i], &w, NULL);
        width = MAX(width, w);
    }
#ifdef HAVE_USB_PODLINK
    if (remote)
    {
        int w;
        s->getstringsize(str(LANG_HANDOFF_USB), &w, NULL);
        width = MAX(width, w);
    }
#endif
    box->width = MIN(width + in.left + in.right, s->lcdwidth - 2 * d->style.edge_margin);
    box->height = (ARRAYLEN(lines) + remote) * s->getcharheight() + in.top + in.bottom;
    box->x = (s->lcdwidth - box->width) / 2;
    box->y = (s->lcdheight - box->height) / 2;
}

static void confirm_draw(struct dialog *d, struct screen *s,
                         struct viewport *content, void *data)
{
    (void)d;
    (void)data;
    content->flags |= VP_FLAG_ALIGN_CENTER;
    s->set_viewport(content);
    s->set_drawmode(DRMODE_FG);
    for (unsigned i = 0; i < ARRAYLEN(lines); ++i)
        s->putsxy(0, i * s->getcharheight(), lines[i]);
#ifdef HAVE_USB_PODLINK
    if (remote_choice())
        s->putsxy(0, ARRAYLEN(lines) * s->getcharheight(), str(LANG_HANDOFF_USB));
#endif
}

static int confirm_action(struct dialog *d, int action, void *data)
{
    uint32_t epoch = *(uint32_t *)data;
    if (!usb_confirm_pending(epoch))
        return DIALOG_ABORT;
    if (remote_choice() && handoff_prompt_wps(epoch))
        return DIALOG_ACCEPT;
    switch (action)
    {
        case ACTION_STD_OK:
        case ACTION_STD_CANCEL:
            if (!d->backlight_on)
                break;
            handoff_usb_dismissed();
            usb_confirm_reply(epoch, action == ACTION_STD_OK);
            return DIALOG_ACCEPT;
        case ACTION_STD_NEXT:
            if (!d->backlight_on || !remote_choice()) break;
            usb_confirm_reply(epoch, false);
            handoff_begin();
            return DIALOG_ACCEPT;
        case ACTION_WPS_PLAY:
        case BUTTON_MULTIMEDIA_PLAYPAUSE:
            if (audio_status() & AUDIO_STATUS_PLAY)
            {
                if (audio_status() & AUDIO_STATUS_PAUSE)
                    unpause_action(true);
                else
                    pause_action(true);
            }
            break;
        default:
            if (action & (SYS_EVENT | BUTTON_MULTIMEDIA))
                default_event_handler(action);
            break;
    }
    return DIALOG_CONTINUE;
}

static const struct button_mapping *confirm_keymap(int context)
{
    (void)context;
    static const struct button_mapping keys[] = {
        { ACTION_STD_OK, BUTTON_SELECT, BUTTON_NONE },
        { ACTION_STD_CANCEL, BUTTON_MENU, BUTTON_NONE },
        { ACTION_STD_PREV, BUTTON_SCROLL_BACK, BUTTON_NONE },
        { ACTION_STD_PREV, BUTTON_SCROLL_BACK | BUTTON_REPEAT, BUTTON_NONE },
        { ACTION_STD_NEXT, BUTTON_SCROLL_FWD, BUTTON_NONE },
        { ACTION_STD_NEXT, BUTTON_SCROLL_FWD | BUTTON_REPEAT, BUTTON_NONE },
        { ACTION_STD_NEXT, BUTTON_RIGHT, BUTTON_NONE },
        { ACTION_WPS_PLAY, BUTTON_PLAY | BUTTON_REL, BUTTON_PLAY },
#ifdef IPOD_ACCESSORY_PROTOCOL
        { ACTION_STD_CANCEL, BUTTON_RC_MENU, BUTTON_NONE },
        /* A remote Play tap is SELECT here: choose Disk Mode */
        { ACTION_STD_OK, BUTTON_RC_PLAY | BUTTON_REL, BUTTON_RC_PLAY },
        { BUTTON_MULTIMEDIA_STOP, BUTTON_RC_PLAY | BUTTON_REPEAT,
          BUTTON_RC_PLAY },
        { BUTTON_MULTIMEDIA_STOP, BUTTON_RC_STOP, BUTTON_NONE },
        { BUTTON_MULTIMEDIA_NEXT, BUTTON_RC_RIGHT | BUTTON_REL,
          BUTTON_RC_RIGHT },
        { BUTTON_MULTIMEDIA_PREV, BUTTON_RC_LEFT | BUTTON_REL,
          BUTTON_RC_LEFT },
        { BUTTON_MULTIMEDIA_VOLUME_UP, BUTTON_RC_VOL_UP, BUTTON_NONE },
        { BUTTON_MULTIMEDIA_VOLUME_UP, BUTTON_RC_VOL_UP | BUTTON_REPEAT,
          BUTTON_NONE },
        { BUTTON_MULTIMEDIA_VOLUME_DOWN, BUTTON_RC_VOL_DOWN, BUTTON_NONE },
        { BUTTON_MULTIMEDIA_VOLUME_DOWN, BUTTON_RC_VOL_DOWN | BUTTON_REPEAT,
          BUTTON_NONE },
#endif
        LAST_ITEM_IN_LIST
    };
    return keys;
}

#if LCD_DEPTH == 16 && LCD_STRIDEFORMAT == HORIZONTAL_STRIDE
#define STOCK_BAND_ROWS 4
#define STOCK_ART_X     100
#define STOCK_ART_W     120
#define STOCK_BTN_X     56
#define STOCK_BTN_W     208

static void stock_put_centered_art(struct stock_canvas *band,
                                   enum stock_art_id id, int y)
{
    stock_art_put(band, id, STOCK_ART_X + (STOCK_ART_W - stock_art[id].width) / 2, y);
}

static void stock_put_centered_text(struct stock_canvas *band, int font,
                                    const char *text, int y, uint32_t rgb)
{
    if (y >= band->y + band->height ||
        y + (int)font_get(font)->height <= band->y)
        return;
    int w = 0;
    font_getstringsize((const unsigned char *)text, &w, NULL, font);
    stock_canvas_text(band, font, text, (LCD_WIDTH - w) / 2, y, rgb);
}

static void stock_draw_pill(struct stock_canvas *band, int font,
                            const char *label, int y, int h, bool selected)
{
    if (y >= band->y + band->height || y + h <= band->y)
        return;
    const uint32_t *sel_grad = selected ? ui_art_selection(h) : NULL;
    int y0 = MAX(y, band->y);
    int y1 = MIN(y + h, band->y + band->height);
    for (int py = y0; py < y1; ++py)
    {
        int row = py - y;
        int inset = (row == 0 || row == h - 1) ? 3 :
                    (row == 1 || row == h - 2) ? 1 : 0;
        int x0 = STOCK_BTN_X + inset;
        int x1 = STOCK_BTN_X + STOCK_BTN_W - inset;
        bool border_row = (row == 0 || row == h - 1);
        uint32_t fill_rgb;
        unsigned alpha;
        if (selected)
        {
            fill_rgb = sel_grad ? sel_grad[row] :
                       (row < h / 2 ? 0x2c82e5u : 0x1665cau);
            alpha = 255;
        }
        else
        {
            fill_rgb = row < h / 2 ? 0xf6f9fcu : 0xdce6f0u;
            alpha = 220;
        }
        uint32_t border_rgb = selected ? 0x104c96u : 0x6f8ba8u;
        for (int px = x0; px < x1; ++px)
        {
            bool is_edge = border_row || px == x0 || px == x1 - 1;
            if (is_edge)
                stock_canvas_blend(band, px, py, border_rgb, 235);
            else if (row == 1 && !selected)
                stock_canvas_blend(band, px, py, 0xffffffu, 230);
            else
                stock_canvas_blend(band, px, py, fill_rgb, alpha);
        }
    }
    int tw = 0, th = 0;
    font_getstringsize((const unsigned char *)label, &tw, &th, font);
    stock_canvas_text(band, font, label,
                      STOCK_BTN_X + (STOCK_BTN_W - tw) / 2,
                      y + (h - th) / 2,
                      selected ? 0xffffffu : 0x182e4au);
}

static void stock_confirm_paint(int top, int bottom, int title_font, int btn_font,
                                int selected, bool remote)
{
    static uint32_t band_pixels[LCD_WIDTH * STOCK_BAND_ROWS];
    int icon_y = remote ? 24 : 28;
    int title_y = remote ? 138 : 144;
    int btn_h = remote ? 20 : 24;
    int btn_gap = remote ? 4 : 6;
    int btn_y0 = remote ? 162 : 172;

    for (int y = top; y < bottom; y += STOCK_BAND_ROWS)
    {
        struct stock_canvas band = {
            band_pixels, 0, y, LCD_WIDTH, MIN(STOCK_BAND_ROWS, bottom - y),
        };
        stock_art_put(&band, STOCK_ART_BACKGROUND_LIGHTBLUE, 0, 0);
        stock_put_centered_art(&band, STOCK_ART_DISKMODEIMAGE_SYNCICON, icon_y);
        stock_put_centered_art(&band, STOCK_ART_DISKMODEIMAGE_CONNECTEDICON, icon_y);
        stock_put_centered_text(&band, title_font, "Computer Connected",
                                title_y, 0xffffffu);
        stock_draw_pill(&band, btn_font, "Connect", btn_y0, btn_h, selected == 0);
        stock_draw_pill(&band, btn_font, "Charge Only",
                        btn_y0 + btn_h + btn_gap, btn_h, selected == 1);
#ifdef HAVE_USB_PODLINK
        if (remote)
            stock_draw_pill(&band, btn_font, str(LANG_HANDOFF_USB),
                            btn_y0 + 2 * (btn_h + btn_gap), btn_h, selected == 2);
#endif
        extras_bar_put(&band, str(LANG_ROCKBOX_TITLE));
        stock_canvas_show(&band, (struct ui_rect){ 0, y, LCD_WIDTH, band.height });
    }
    lcd_update_rect(0, top, LCD_WIDTH, bottom - top);
}

static void confirm_run_stock(uint32_t epoch)
{
    bool outer_inhibit = ui_flush_inhibited();
    ui_inhibit_flush(false);
    ui_scene_interrupt();
    screens[SCREEN_MAIN].scroll_stop();

    int saved_handle = core_alloc_free_space(FRAMEBUFFER_SIZE);
    fb_data *saved = saved_handle > 0 ? core_get_data_pinned(saved_handle) : NULL;
    if (saved)
        memcpy(saved, lcd_framebuffer_default.fb_ptr, FRAMEBUFFER_SIZE);

    int glyphs = global_settings.glyphs_to_cache;
    int title_font = ui_theme_current_font_load(UI_FONT_WPS_TITLE, glyphs);
    int btn_font = ui_theme_current_font_load(UI_FONT_BODY, glyphs);
    if (title_font < 0)
        title_font = FONT_UI;
    if (btn_font < 0)
        btn_font = FONT_UI;

    if (button_status() & ~(BUTTON_SCROLL_BACK | BUTTON_SCROLL_FWD))
        action_wait_for_release_preserve_queue();

    bool remote = false;
#ifdef HAVE_USB_PODLINK
    remote = remote_choice();
#endif
    int count = remote ? 3 : 2;
    int selected = 0;
    bool keep_screen = false;

    stock_confirm_paint(0, LCD_HEIGHT, title_font, btn_font, selected, remote);

    while (usb_confirm_pending(epoch))
    {
        if (remote_choice() && handoff_prompt_wps(epoch))
            break;
        bool bl_on = is_backlight_on(false);
        int action = get_custom_action(CONTEXT_PLUGIN, HZ / 10, confirm_keymap);
        if (action == ACTION_NONE)
            continue;
        if (action == ACTION_STD_PREV || action == ACTION_STD_NEXT)
        {
            int next = (action == ACTION_STD_NEXT)
                       ? (selected + 1) % count
                       : (selected + count - 1) % count;
            if (next != selected)
            {
                selected = next;
                stock_confirm_paint(160, LCD_HEIGHT, title_font, btn_font,
                                    selected, remote);
            }
            continue;
        }
        if (action == ACTION_STD_OK)
        {
            if (!bl_on)
                continue;
            if (selected == 0)
            {
                handoff_usb_dismissed();
                usb_confirm_reply(epoch, true);
                keep_screen = true;
            }
            else if (selected == 1)
            {
                handoff_usb_dismissed();
                usb_confirm_reply(epoch, false);
            }
#ifdef HAVE_USB_PODLINK
            else if (remote)
            {
                usb_confirm_reply(epoch, false);
                handoff_begin();
            }
#endif
            break;
        }
        if (action == ACTION_STD_CANCEL)
        {
            if (!bl_on)
                continue;
            handoff_usb_dismissed();
            usb_confirm_reply(epoch, false);
            break;
        }
        if (action == ACTION_WPS_PLAY || action == BUTTON_MULTIMEDIA_PLAYPAUSE)
        {
            if (audio_status() & AUDIO_STATUS_PLAY)
            {
                if (audio_status() & AUDIO_STATUS_PAUSE)
                    unpause_action(true);
                else
                    pause_action(true);
            }
            continue;
        }
        if (action & (SYS_EVENT | BUTTON_MULTIMEDIA))
            default_event_handler(action);
    }

    if (title_font != FONT_UI)
        font_unload(title_font);
    if (btn_font != FONT_UI)
        font_unload(btn_font);
    extras_bar_release();

    if (saved)
    {
        if (!keep_screen)
        {
            memcpy(lcd_framebuffer_default.fb_ptr, saved, FRAMEBUFFER_SIZE);
            ui_mark_dirty(SCREEN_MAIN);
            ui_flush_dirty();
        }
        core_put_data_pinned(saved);
        core_free(saved_handle);
    }
    ui_inhibit_flush(outer_inhibit);
}
#endif

void gui_usb_confirm_run(uint32_t epoch)
{
    static const struct dialog_callbacks cb = {
        .measure = confirm_measure,
        .draw = confirm_draw,
        .on_action = confirm_action,
    };
    if (!usb_confirm_pending(epoch))
        return;
    rock_pitch_revoke();
    if (handoff_prompt_wps(epoch)) return;
#ifdef HAVE_USB_PODLINK
    handoff_sheet_interrupt();
#endif
    backlight_on();
#if LCD_DEPTH == 16 && LCD_STRIDEFORMAT == HORIZONTAL_STRIDE
    if (fruit_menu_active() && stock_art_ready())
    {
        confirm_run_stock(epoch);
        goto done;
    }
#endif
    struct dialog d;
    dialog_init(&d, CONTEXT_STD, NULL, NULL, &cb, &epoch);
    d.motion_route = "usb";
    d.keymap = confirm_keymap;
    dialog_run(&d, HZ / 10);
#if LCD_DEPTH == 16 && LCD_STRIDEFORMAT == HORIZONTAL_STRIDE
done:
#endif
#if defined(IPOD_6G) || defined(IPOD_VIDEO)
    if (global_settings.animations == UI_ANIMATIONS_ON)
        action_wait_for_release_preserve_queue();
    else
#endif
        action_wait_for_release();
}
#endif

static const char *const lineout_lines[] = {
    "Dock connected",
    "Line Out active",
};

static void lineout_measure(struct dialog *d, struct screen *s,
                            struct viewport *box, void *data)
{
    (void)data;
    struct dialog_insets in;
    dialog_get_insets(&d->style, &in);
    int width = 0;
    for (unsigned i = 0; i < ARRAYLEN(lineout_lines); ++i)
    {
        int w;
        s->getstringsize(lineout_lines[i], &w, NULL);
        width = MAX(width, w);
    }
    box->width = MIN(width + in.left + in.right,
                     s->lcdwidth - 2 * d->style.edge_margin);
    box->height = ARRAYLEN(lineout_lines) * s->getcharheight()
                + in.top + in.bottom;
    box->x = (s->lcdwidth - box->width) / 2;
    box->y = (s->lcdheight - box->height) / 2;
}

static void lineout_draw(struct dialog *d, struct screen *s,
                         struct viewport *content, void *data)
{
    (void)d;
    (void)data;
    content->flags |= VP_FLAG_ALIGN_CENTER;
    s->set_viewport(content);
    s->set_drawmode(DRMODE_FG);
    for (unsigned i = 0; i < ARRAYLEN(lineout_lines); ++i)
        s->putsxy(0, i * s->getcharheight(), lineout_lines[i]);
}

static int lineout_action(struct dialog *d, int action, void *data)
{
    (void)d;
    long start = *(long *)data;
    if (TIME_AFTER(current_tick, start + 2 * HZ))
        return DIALOG_ACCEPT;
    switch (action)
    {
        case ACTION_STD_OK:
        case ACTION_STD_CANCEL:
        case ACTION_STD_NEXT:
        case ACTION_STD_PREV:
        case ACTION_WPS_PLAY:
            return DIALOG_ACCEPT;
        default:
            return DIALOG_CONTINUE;
    }
}

void gui_lineout_notice_run(void)
{
    static bool active = false;
    if (active)
        return;
    active = true;
    static const struct dialog_callbacks cb = {
        .measure = lineout_measure,
        .draw = lineout_draw,
        .on_action = lineout_action,
    };
    backlight_on();
    long started = current_tick;
    struct dialog d;
    dialog_init(&d, CONTEXT_STD, NULL, NULL, &cb, &started);
    d.motion_route = "usb";
    dialog_run(&d, HZ / 10);
    active = false;
}
