/***************************************************************************
 * Original code from RockBox
 * was: apps/menus/sound_menu.c
 * Copyright (C) 2007 Jonathan Gordon
 * GNU General Public License (version 2+)
 *
 * Sound settings menu: volume, bass, treble, balance and the
 * channel/stereo options.
 ****************************************************************************/

#include <stdbool.h>
#include <stddef.h>
#include <limits.h>
#include "config.h"
#include "sound.h"
#include "lang.h"
#include "input/action.h"
#include "settings/settings.h"
#include "widgets/menu.h"
#include "eq_settings.h"
#include "exported_settings.h"
#include "common_settings.h"
#include "widgets/splash.h"
#include "kernel.h"
#include "speech/talk.h"
#include "widgets/option_select.h"
#include "system/volume.h"
#include "sound_settings.h"

static const char* vol_limit_format(char* buffer, size_t buffer_size, int value,
                      const char* unit)
{
    (void)unit;
    format_sound_value(buffer, buffer_size, SOUND_VOLUME, value);
    return buffer;
}

/* Volume Limit as a number range. Its settings table entry is a custom setting,
 * since its default is the codec's greatest volume, and so has no range; this
 * stands in for it on its own screen and on its menu row. */
const struct settings_list *volume_limit_setting(void)
{
    static struct int_setting volume_limit_int_setting;
    static struct settings_list setting;

    volume_limit_int_setting = (struct int_setting)
    {
        .option_callback = NULL,
        .unit = UNIT_DB,
        .step = sound_steps(SOUND_VOLUME),
        .min = sound_min(SOUND_VOLUME),
        .max = sound_max(SOUND_VOLUME),
        .formatter = vol_limit_format,
        .get_talk_id = NULL
    };

    setting.flags = F_BANFROMQS|F_INT_SETTING|F_T_INT|F_NO_WRAP;
    setting.lang_id = LANG_VOLUME_LIMIT;
    setting.default_val.int_ = volume_limit_int_setting.max;
    setting.int_setting = &volume_limit_int_setting;
    setting.setting = &global_settings.volume_limit;
    return &setting;
}

/** Sound menu **/
MENUITEM_SETTING_EXPORTED(volume_item, &global_status.volume, NULL);

/* Keyclick menu */
MENUITEM_SETTING(keyclick, &global_settings.keyclick, NULL);
MENUITEM_SETTING(keyclick_hardware, &global_settings.keyclick_hardware, NULL);
MAKE_MENU(keyclick_menu, ID2P(LANG_KEYCLICK), 0, Icon_NOICON,
          &keyclick, &keyclick_hardware);

MAKE_MENU(sound_settings, ID2P(LANG_SOUND_SETTINGS), NULL, Icon_Audio,
          &volume_item,
          &equalizer_menu,
          &keyclick_menu
         );
