/***************************************************************************
 * Original code from RockBox
 * was: apps/menus/playback_menu.c
 * Copyright (C) 2007 Jonathan Gordon
 * GNU General Public License (version 2+)
 *
 * Playback settings menu: shuffle, repeat, crossfade, replaygain, resume
 * and buffering options.
 ****************************************************************************/

#include <stdbool.h>
#include <stddef.h>
#include <limits.h>
#include "config.h"
#include "lang.h"
#include "input/action.h"
#include "widgets/splash.h"
#include "settings/settings.h"
#include "widgets/menu.h"
#include "kernel.h"
#include "playlist/playlist.h"
#include "audio.h"
#include "metadata/cuesheet.h"
#include "system/volume.h"
#include "audio/playback.h"
#include "pcm_sampr.h"
#include "speech/talk.h"
#include "exported_settings.h"   /* the playlist and resume menus */

/** Playback menu **/
MENUITEM_SETTING(shuffle_item, &global_settings.shuffle_mode, NULL);
MENUITEM_SETTING(repeat_mode, &global_settings.repeat_mode, NULL);
MENUITEM_SETTING(play_selected, &global_settings.play_selected, NULL);
MENUITEM_SETTING(play_frequency, &global_settings.play_frequency, NULL);
MENUITEM_SETTING(playback_log, &global_settings.playback_log, NULL);

#if CONFIG_CPU == S5L8702 && !defined(SIMULATOR)
#include "screens/settings/library_conversion.h"
MENUITEM_FUNCTION(convert_library, 0, ID2P(LANG_CONVERT_LIBRARY_48),
                  library_conversion_run, NULL, Icon_NOICON);
#endif

MAKE_MENU(playback_settings,ID2P(LANG_PLAYBACK),0,
          Icon_Playback_menu,
          &shuffle_item, &repeat_mode, &play_selected
          ,&play_frequency
        ,&playback_log
#if CONFIG_CPU == S5L8702 && !defined(SIMULATOR)
          ,&convert_library
#endif
          ,&playlist_settings
         );

