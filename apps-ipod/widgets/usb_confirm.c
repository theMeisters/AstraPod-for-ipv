/* PodBox USB consent popup. GNU General Public License, version 2+.
 * Uses the shared popup frame over the current screen; playback stays live. */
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
#include "lang.h"
#include "audio.h"
#include "backlight.h"
#include "font.h"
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

static const char *const apple_subtitle[] = {
    "Connect as a USB disk to transfer files,",
    "or charge while keeping playback.",
};

static bool remote_choice(void)
{
    return handoff_capable() && !cider_active() &&
           (audio_status() & (AUDIO_STATUS_PLAY | AUDIO_STATUS_PAUSE)) == AUDIO_STATUS_PLAY;
}

static void draw_apple_action_row(struct screen *s, struct viewport *content,
                                  int y, int h, const char *key_tag,
                                  const char *label, bool primary)
{
    int w = content->width;
    unsigned top_fill = primary ? LCD_RGBPACK(40, 66, 114) : LCD_RGBPACK(30, 50, 88);
    unsigned bot_fill = primary ? LCD_RGBPACK(25, 45, 84)  : LCD_RGBPACK(20, 36, 68);
    unsigned border   = primary ? LCD_RGBPACK(110, 144, 198) : LCD_RGBPACK(72, 98, 140);
    unsigned shine    = primary ? LCD_RGBPACK(96, 128, 178) : LCD_RGBPACK(66, 90, 130);
    unsigned key_col  = LCD_RGBPACK(142, 184, 246);

    s->set_viewport(content);
    s->set_drawmode(DRMODE_FG);
    s->set_foreground(bot_fill);
    fill_round_rect(s, 0, y, w, h, 5);
    /* Upper glass half-sheen */
    s->set_foreground(top_fill);
    fill_round_rect(s, 1, y + 1, w - 2, h / 2, 4);
    s->set_foreground(shine);
    s->hline(4, w - 5, y + 1);
    s->set_foreground(border);
    draw_round_rect(s, 0, y, w, h, 5, 1);

    int text_font = content->font;
    int tag_font = FONT_SYSFIXED;
    int kw = 0, kh = 0, lw = 0, lh = 0;
    font_getstringsize((const unsigned char *)key_tag, &kw, &kh, tag_font);
    font_getstringsize((const unsigned char *)label, &lw, &lh, text_font);

    /* Left key badge */
    struct viewport kv = *content;
    kv.font = tag_font;
    kv.fg_pattern = key_col;
    kv.bg_pattern = bot_fill;
    kv.flags &= ~VP_FLAG_ALIGN_CENTER;
    s->set_viewport(&kv);
    s->set_drawmode(DRMODE_FG);
    s->putsxy(10, y + (h - kh) / 2, key_tag);

    /* Centered action label */
    struct viewport lv = *content;
    lv.font = text_font;
    lv.fg_pattern = LCD_WHITE;
    lv.bg_pattern = bot_fill;
    lv.flags &= ~VP_FLAG_ALIGN_CENTER;
    s->set_viewport(&lv);
    s->set_drawmode(DRMODE_FG);
    int tx = MAX(10 + kw + 10, (w - lw) / 2);
    s->putsxy(tx, y + (h - lh) / 2, label);
    s->set_viewport(content);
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

    if (fruit_menu_active())
    {
        int title_font = font_get_ui_bold();
        int sub_font = FONT_SYSFIXED;
        int th = font_get(title_font)->height;
        int sh = font_get(sub_font)->height;
        int row_h = MAX(24, s->getcharheight() + 8);
        int rows = 2 + (remote ? 1 : 0);
        int content_h = th + 6 + (int)ARRAYLEN(apple_subtitle) * (sh + 2) +
                        10 + rows * row_h + (rows - 1) * 7;
        box->width = MIN(264, s->lcdwidth - 2 * d->style.edge_margin);
        box->height = MIN(content_h + in.top + in.bottom, s->lcdheight - 16);
        box->x = (s->lcdwidth - box->width) / 2;
        box->y = (s->lcdheight - box->height) / 2;
        return;
    }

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
    if (fruit_menu_active())
    {
        int title_font = font_get_ui_bold();
        int sub_font = FONT_SYSFIXED;
        int th = font_get(title_font)->height;
        int sh = font_get(sub_font)->height;
        int row_h = MAX(24, s->getcharheight() + 8);
        int y = 0;

        /* Bold centered title */
        struct viewport tv = *content;
        tv.font = title_font;
        tv.fg_pattern = LCD_WHITE;
        tv.flags |= VP_FLAG_ALIGN_CENTER;
        s->set_viewport(&tv);
        s->set_drawmode(DRMODE_FG);
        s->putsxy(0, y, "Computer Connected");
        y += th + 6;

        /* Soft silver-blue centered description */
        struct viewport sv = *content;
        sv.font = sub_font;
        sv.fg_pattern = LCD_RGBPACK(202, 216, 240);
        sv.flags |= VP_FLAG_ALIGN_CENTER;
        s->set_viewport(&sv);
        s->set_drawmode(DRMODE_FG);
        for (unsigned i = 0; i < ARRAYLEN(apple_subtitle); ++i)
        {
            s->putsxy(0, y, apple_subtitle[i]);
            y += sh + 2;
        }
        y += 10;

        draw_apple_action_row(s, content, y, row_h, "MENU", "Charge Only", false);
        y += row_h + 7;
        draw_apple_action_row(s, content, y, row_h, "SELECT", "Connect", true);
#ifdef HAVE_USB_PODLINK
        if (remote_choice())
        {
            y += row_h + 7;
            draw_apple_action_row(s, content, y, row_h, "NEXT",
                                  str(LANG_HANDOFF_USB), false);
        }
#endif
        return;
    }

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
    struct dialog d;
    dialog_init(&d, CONTEXT_STD, NULL, NULL, &cb, &epoch);
    d.motion_route = "usb";
    d.keymap = confirm_keymap;
    dialog_run(&d, HZ / 10);
#if defined(IPOD_6G) || defined(IPOD_VIDEO)
    if (global_settings.animations)
        action_wait_for_release_preserve_queue();
    else
#endif
        action_wait_for_release();
}
#endif
