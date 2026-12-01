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
#include "ui/native_theme_runtime.h"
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
