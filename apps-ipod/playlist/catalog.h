/***************************************************************************
 * Original code from RockBox
 * was: apps/playlist_catalog.h
 * Copyright (C) 2006 Sebastian Henriksen, Hardeep Sidhu
 * GNU General Public License (version 2+)
 *
 * Interface to catalog.c.
 ****************************************************************************/
#ifndef _PLAYLIST_CATALOG_H_
#define _PLAYLIST_CATALOG_H_

/* Gets the configured playlist catalog dir */
void catalog_get_directory(char* dirbuf, size_t dirbuf_sz);

/* Set the playlist catalog dir */
void catalog_set_directory(const char* directory);

/*
 * View list of playlists in catalog.
 *  ret : true if item was selected
 */
bool catalog_view_playlists(void);

#endif
