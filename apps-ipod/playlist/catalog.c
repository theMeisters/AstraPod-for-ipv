/***************************************************************************
 * Original code from RockBox
 * was: apps/playlist_catalog.c
 * Copyright (C) 2006 Sebastian Henriksen, Hardeep Sidhu
 * GNU General Public License (version 2+)
 *
 * The playlist catalogue: the directory of saved .m3u files, and adding
 * tracks or directories to them.
 ****************************************************************************/

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "string-extra.h"
#include "input/action.h"
#include "dir.h"
#include "file.h"
#include "screens/browse/browser_disk.h"
#include "kernel.h"
#include "widgets/keyboard.h"
#include "lang.h"
#include "widgets/list.h"
#include "system/strutil.h"
#include "pathfuncs.h"
#include "screens/context_menu.h"
#include "playlist.h"
#include "settings/settings.h"
#include "rbpaths.h"
#include "widgets/splash.h"
#include "screens/browse/browser.h"
#include "widgets/yesno.h"
#include "files/filetypes.h"
#include "debug.h"
#include "catalog.h"
#include "speech/talk.h"
#include "viewer.h"
#include "screens/system/playlist_search.h"
#include "root_menu.h"
#include "general.h"
#include "ui/scene.h"

enum catbrowse_status_flags{
    CATBROWSE_NOTHING = 0,
    CATBROWSE_CATVIEW,
    CATBROWSE_PLAYLIST
};

/* keep track of most recently used playlist */
static char most_recent_playlist[MAX_PATH];
/* we need playlist_dir_length for easy removal of playlist dir prefix */
static size_t playlist_dir_length;
/* keep track of what browser(s) are current to prevent reentry */
static int browser_status = CATBROWSE_NOTHING;

static size_t get_directory(char* dirbuf, size_t dirbuf_sz)
{
    const char *pl_dir = PLAYLIST_CATALOG_DEFAULT_DIR;

    /* directory config is of the format: "dir: /path/to/dir" */
    if (global_settings.playlist_catalog_dir[0] != '\0')
    {
        pl_dir = global_settings.playlist_catalog_dir;
    }

    return path_append(dirbuf, pl_dir, PA_SEP_SOFT, dirbuf_sz);
}

/* Retrieve playlist directory from config file and verify it exists
 * attempts to create directory
 * catalog dir is returned in dirbuf */
static int initialize_catalog_buf(char* dirbuf, size_t dirbuf_sz)
{
    playlist_dir_length = get_directory(dirbuf, dirbuf_sz);
    if (playlist_dir_length >= dirbuf_sz)
    {
        return -2;
    }

    if (!dir_exists(dirbuf))
    {
        if (mkdir(dirbuf) < 0) {
            if (global_settings.talk_menu) {
                talk_id(LANG_CATALOG_NO_DIRECTORY, true);
                talk_dir_or_spell(dirbuf, NULL, true);
                talk_force_enqueue_next();
            }
            /* (voiced above) */
            splashf(HZ*2, str(LANG_CATALOG_NO_DIRECTORY), dirbuf);
            return -1;
        }
        else {
            memset(most_recent_playlist, 0, sizeof(most_recent_playlist));
        }
    }

    return 0;
}

/* Retrieve playlist directory from config file and verify it exists
 * attempts to create directory
 * Don't inline as we want the stack to be freed ASAP */
static NO_INLINE int initialize_catalog(void)
{
    char playlist_dir[MAX_PATH];

    return initialize_catalog_buf(playlist_dir, sizeof(playlist_dir));
}

void catalog_set_directory(const char* directory)
{
    if (directory == NULL)
    {
        global_settings.playlist_catalog_dir[0] = '\0';
    }
    else
    {
        path_append(global_settings.playlist_catalog_dir, directory,
                    PA_SEP_SOFT, sizeof(global_settings.playlist_catalog_dir));
    }
    initialize_catalog();
}

void catalog_get_directory(char* dirbuf, size_t dirbuf_sz)
{
    if (initialize_catalog_buf(dirbuf, dirbuf_sz) < 0)
    {
        dirbuf[0] = '\0';
        return;
    }
}

/* The playlist viewer slides over the catalogue and back. The keys only
 * compare. */
static struct ui_scene viewer_scene;
static const char catalog_page, viewer_page;

/* Display all playlists in catalog.  Selected "playlist" is returned.
 * If status is CATBROWSE_CATVIEW then we're not adding anything into playlist */
static int display_playlists(char* playlist, enum catbrowse_status_flags status)
{
    static bool reopen_last_playlist = false;
    static int most_recent_selection = 0;
    int result = -1;
    char selected_playlist[MAX_PATH];
    selected_playlist[0] = '\0';

    browser_status |= status;
    bool view = (status == CATBROWSE_CATVIEW);

    struct browse_context browse = {
        .dirfilter = SHOW_M3U,
        /* The Search row only when this is the catalogue being browsed. The
         * other caller is the "add to which playlist?" picker, where the
         * question is which of these to write to and a box that opens one for
         * reading answers something else. */
        .flags = BROWSE_SELECTONLY
                 | (view ? 0 : BROWSE_NO_CONTEXT_MENU),
        .title = str(LANG_PLAYLISTS),
        .icon = Icon_Playlist,
        .root = selected_playlist,
        .selected = &most_recent_playlist[playlist_dir_length + 1],
        .buf = selected_playlist,
        .bufsize = sizeof(selected_playlist),
    };

restart:
    /* set / restore the root directory for the browser */
    catalog_get_directory(selected_playlist, sizeof(selected_playlist));
    browse.flags &= ~BROWSE_SELECTED;

    if (view && reopen_last_playlist)
    {
        switch (playlist_viewer_ex(most_recent_playlist, &most_recent_selection))
        {
            case PLAYLIST_VIEWER_OK:
            {
                result = 0;
                break;
            }
            case PLAYLIST_VIEWER_CANCEL:
            {
                reopen_last_playlist = false;
                ui_scene_enter(&viewer_scene, &viewer_page, &catalog_page,
                               false, false);
                goto restart;
            }
            case PLAYLIST_VIEWER_USB:
            case PLAYLIST_VIEWER_MAINMENU:
            /* Fall through */
            default:
                break;
        }
    }
    else /* browse playlist dir */
    {
        int browse_ret = rockbox_browse(&browse);

        /* The catalogue's Search row. Run here rather than handed up to
         * root_menu.c: leaving the box belongs back in the catalogue, which is
         * where the search started, and the restart below is already how this
         * screen returns from the playlist viewer. */
        if (browse_ret == GO_TO_PLAYLIST_SEARCH)
        {
            browse_ret = playlist_search_run();
            if (browse_ret == GO_TO_PREVIOUS)
                goto restart;
        }

        if (browse_ret == GO_TO_WPS
            || (view && browse_ret == GO_TO_PREVIOUS_MUSIC))
            result = 0;
    }

    if (browse.flags & BROWSE_SELECTED) /* User picked a playlist */
    {
        if (strcmp(most_recent_playlist, selected_playlist)) /* isn't most recent one */
        {
            path_append(most_recent_playlist, selected_playlist,
                        PA_SEP_SOFT, sizeof(most_recent_playlist));
            most_recent_selection = 0;
            reopen_last_playlist = false;
        }

        if (view) /* display playlist contents */
        {
            ui_scene_enter(&viewer_scene, &catalog_page, &viewer_page, true,
                           false);
            switch (playlist_viewer_ex(selected_playlist, &most_recent_selection)) {
                case PLAYLIST_VIEWER_OK:
                {
                    reopen_last_playlist = true;
                    result = 0;
                    break;
                }
                case PLAYLIST_VIEWER_CANCEL:
                {
                    ui_scene_enter(&viewer_scene, &viewer_page, &catalog_page,
                                   false, false);
                    goto restart;
                }
                case PLAYLIST_VIEWER_USB:
                case PLAYLIST_VIEWER_MAINMENU:
                /* Fall through */
                default:
                    reopen_last_playlist = true;
                    break;
            }
        }
        else /* we're just adding something to a playlist */
        {
            result = 0;
            strmemccpy(playlist, selected_playlist, MAX_PATH);
        }
    }
    browser_status &= ~status;
    return result;
}

bool catalog_view_playlists(void)
{
    if ((browser_status & CATBROWSE_CATVIEW) == CATBROWSE_CATVIEW)
        return false;

    if (initialize_catalog() < 0)
        return false;

    return (display_playlists(NULL, CATBROWSE_CATVIEW) >= 0);
}
