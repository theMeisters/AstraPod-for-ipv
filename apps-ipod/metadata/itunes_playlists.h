/***************************************************************************
 * GNU General Public License (version 2+)
 *
 * Read-only iTunesDB playlist importer: exports non-master iTunesDB
 * playlists into /Playlists/<name>.m3u8 so Rockbox/AstraPod can browse
 * and play playlists synced from iTunes/Finder.
 ****************************************************************************/
#ifndef ITUNES_PLAYLISTS_H
#define ITUNES_PLAYLISTS_H

/* Import playlists from /iPod_Control/iTunes/iTunesDB into the playlist
 * catalog directory (/Playlists). Returns the number of playlists written,
 * or 0 if iTunesDB is absent or contains no user playlists. */
int itunes_playlists_import(void);

#endif
