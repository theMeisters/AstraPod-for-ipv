/***************************************************************************
 * Original code from RockBox
 * was: apps/menus/playlist_menu.c
 * Copyright (C) 2007 Jonathan Gordon
 * GNU General Public License (version 2+)
 *
 * Playlist settings and the playlist catalogue menu entries.
 ****************************************************************************/

#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include "config.h"
#include "ui/frame.h"
#include "ui/statusbar.h"
#include "lang.h"
#include "kernel.h"
#include "input/action.h"
#include "settings/settings.h"
#include "string-extra.h"
#include "widgets/menu.h"
#include "playlist/playlist.h"
#include "playlist/viewer.h"

static int playlist_view_(void)
{
    playlist_viewer_ex(NULL, NULL);
    FOR_NB_SCREENS(i) /* Playlist Viewer defers skin updates when popping its activity */
        sb_update(i, true);
    ui_flush_dirty();
    return 0;
}
MENUITEM_FUNCTION(view_cur_playlist, 0,
                  ID2P(LANG_VIEW_DYNAMIC_PLAYLIST),
                  playlist_view_, NULL, Icon_NOICON);
MENUITEM_SETTING(recursive_dir_insert, &global_settings.recursive_dir_insert, NULL);

/* Playlist viewer settings submenu */
MENUITEM_SETTING(show_icons, &global_settings.playlist_viewer_icons, NULL);
MENUITEM_SETTING(show_indices, &global_settings.playlist_viewer_indices, NULL);
MENUITEM_SETTING(track_display,
                 &global_settings.playlist_viewer_track_display, NULL);
MAKE_MENU(viewer_settings_menu, ID2P(LANG_PLAYLISTVIEWER_SETTINGS),
          NULL, Icon_Playlist,
          &show_icons, &show_indices, &track_display);

/* Current Playlist submenu */
MENUITEM_SETTING(warn_on_erase, &global_settings.warnon_erase_dynplaylist, NULL);
MENUITEM_SETTING(party_mode, &global_settings.party_mode, NULL);
MENUITEM_SETTING(keep_current_track_on_replace, &global_settings.keep_current_track_on_replace_playlist, NULL);
MENUITEM_SETTING(show_shuffled_adding_options, &global_settings.show_shuffled_adding_options, NULL);
MAKE_MENU(currentplaylist_settings_menu, ID2P(LANG_CURRENT_PLAYLIST),
          NULL, Icon_Playlist,
          &warn_on_erase,
          &party_mode,
          &keep_current_track_on_replace,
          &show_shuffled_adding_options);

MENUITEM_SETTING(sort_playlists, &global_settings.sort_playlists, NULL);
MAKE_MENU(playlist_settings, ID2P(LANG_PLAYLISTS), NULL,
          Icon_Playlist,
          &sort_playlists, &viewer_settings_menu, &recursive_dir_insert,
          &currentplaylist_settings_menu);
MAKE_MENU(playlist_options, ID2P(LANG_PLAYLISTS), NULL,
          Icon_Playlist,
          &view_cur_playlist);
