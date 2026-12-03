/***************************************************************************
 * GNU General Public License (version 2+)
 *
 * Read-only iTunesDB playlist importer.
 ****************************************************************************/
#include "config.h"
#include "itunes_playlists.h"
#include "itunes_art.h"
#include "core_alloc.h"
#include "file.h"
#include "dir.h"
#include "kernel.h"
#include "settings/settings.h"
#include "rbpaths.h"
#include "playlist/catalog.h"
#include "system.h"
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

struct itdb_track {
    uint32_t id;
    off_t text;
    uint32_t bytes;
};

struct itdb_rec {
    off_t at, body, end;
    unsigned char h[48];
};

static uint32_t le32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool read_at(int fd, off_t at, void *out, size_t n)
{
    if (lseek(fd, at, SEEK_SET) != at)
        return false;
    return read(fd, out, n) == (ssize_t)n;
}

static bool rec_at(int fd, off_t at, off_t end, const char *kind,
                   struct itdb_rec *r, bool whole_section)
{
    memset(r, 0, sizeof(*r));
    if (at < 0 || at > end || end - at < 12 || !read_at(fd, at, r->h, 12) ||
        memcmp(r->h, kind, 4))
        return false;
    uint32_t header = le32(r->h + 4);
    uint32_t size = whole_section ? (uint32_t)(end - at) : le32(r->h + 8);
    if (header < 12 || size < header || size > (uint64_t)(end - at))
        return false;
    r->at = at;
    r->body = at + header;
    r->end = at + size;
    return read_at(fd, at, r->h, MIN(header, sizeof(r->h)));
}

static bool find_mhsd_list(int fd, uint32_t target_type, const char *list_tag,
                           struct itdb_rec *out)
{
    struct itdb_rec root, mhsd;
    off_t end = ffilesize(fd);
    if (end < 12 || !rec_at(fd, 0, end, "mhbd", &root, false))
        return false;
    for (off_t at = root.body; at < root.end; at = mhsd.end)
    {
        if (!rec_at(fd, at, root.end, "mhsd", &mhsd, false) ||
            mhsd.body - mhsd.at < 16)
            return false;
        if (le32(mhsd.h + 12) == target_type)
            return rec_at(fd, mhsd.body, mhsd.end, list_tag, out, true);
    }
    return false;
}

static bool decode_itdb_string(int fd, off_t at, uint32_t bytes, bool is_path,
                               char *out, size_t cap)
{
    size_t used = 0;
    if (bytes > 4096 || (bytes & 1))
        return false;
    while (bytes >= 2)
    {
        unsigned char b[2];
        if (!read_at(fd, at, b, 2))
            return false;
        at += 2;
        bytes -= 2;
        uint32_t c = (uint32_t)b[0] | ((uint32_t)b[1] << 8);
        if (!c)
            break;
        if (c >= 0xd800 && c <= 0xdbff)
        {
            if (bytes < 2 || !read_at(fd, at, b, 2))
                return false;
            uint32_t low = (uint32_t)b[0] | ((uint32_t)b[1] << 8);
            if (low < 0xdc00 || low > 0xdfff)
                return false;
            c = 0x10000 + ((c - 0xd800) << 10) + low - 0xdc00;
            at += 2;
            bytes -= 2;
        }
        else if (c >= 0xdc00 && c <= 0xdfff)
            return false;

        if (c < 128)
        {
            if (used + 1 >= cap)
                return false;
            out[used++] = (is_path && c == ':') ? '/' : (char)c;
        }
        else
        {
            unsigned n = c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
            if (used + n >= cap)
                return false;
            for (unsigned j = n - 1; j; j--)
            {
                out[used + j] = (char)(0x80 | (c & 63));
                c >>= 6;
            }
            out[used] = (char)((n == 2 ? 0xc0 : n == 3 ? 0xe0 : 0xf0) | c);
            used += n;
        }
    }
    out[used] = '\0';
    return used > 0;
}

static int cmp_track_id(const void *a, const void *b)
{
    const struct itdb_track *ta = a;
    const struct itdb_track *tb = b;
    return ta->id < tb->id ? -1 : ta->id > tb->id;
}

static const struct itdb_track *find_track(const struct itdb_track *tracks,
                                           unsigned count, uint32_t id)
{
    unsigned lo = 0, hi = count;
    while (lo < hi)
    {
        unsigned mid = lo + (hi - lo) / 2;
        if (tracks[mid].id < id)
            lo = mid + 1;
        else if (tracks[mid].id > id)
            hi = mid;
        else
            return &tracks[mid];
    }
    return NULL;
}

static void sanitize_filename(char *name)
{
    for (char *p = name; *p; p++)
    {
        unsigned char c = (unsigned char)*p;
        if (c < ' ' || strchr("/\\:*?\"<>|", *p))
            *p = '_';
    }
}

int itunes_playlists_import(void)
{
    int fd = open(ITUNES_CONTROL "/iTunes/iTunesDB", O_RDONLY);
    if (fd < 0)
        return 0;

    int tracks_handle = -1;
    struct itdb_track *tracks = NULL;
    unsigned track_count = 0;
    int imported = 0;

    struct itdb_rec mhlt, mhit, mhod;
    if (!find_mhsd_list(fd, 1, "mhlt", &mhlt))
        goto out;

    unsigned capacity = le32(mhlt.h + 8);
    if (!capacity || capacity > (uint64_t)(mhlt.end - mhlt.body) / 0x78 ||
        capacity > INT_MAX / sizeof(*tracks))
        goto out;
    if (core_allocatable() < (size_t)capacity * sizeof(*tracks))
        goto out;
    tracks_handle = core_alloc_free_space((size_t)capacity * sizeof(*tracks));
    if (tracks_handle <= 0)
        goto out;
    tracks = core_get_data_pinned(tracks_handle);

    for (off_t at = mhlt.body; at < mhlt.end; at = mhit.end)
    {
        if (!rec_at(fd, at, mhlt.end, "mhit", &mhit, false) ||
            mhit.body - mhit.at < 0x78)
            goto out;
        uint32_t track_id = le32(mhit.h + 16);
        for (off_t q = mhit.body; q < mhit.end; q = mhod.end)
        {
            if (!rec_at(fd, q, mhit.end, "mhod", &mhod, false) ||
                mhod.body - mhod.at < 16)
                goto out;
            if (le32(mhod.h + 12) != 2 || mhod.end - mhod.body < 16)
                continue;
            unsigned char hdr[16];
            if (!read_at(fd, mhod.body, hdr, sizeof(hdr)))
                goto out;
            uint32_t bytes = le32(hdr + 4);
            if (bytes > (uint64_t)(mhod.end - mhod.body - 16))
                continue;
            if (track_count < capacity)
                tracks[track_count++] = (struct itdb_track){
                    .id = track_id,
                    .text = mhod.body + 16,
                    .bytes = bytes,
                };
            break;
        }
        yield();
    }

    if (!track_count)
        goto out;
    qsort(tracks, track_count, sizeof(*tracks), cmp_track_id);

    struct itdb_rec mhlp, mhyp, item;
    if (!find_mhsd_list(fd, 2, "mhlp", &mhlp))
        goto out;

    const char *pl_dir = global_settings.playlist_catalog_dir[0]
                             ? (const char *)global_settings.playlist_catalog_dir
                             : PLAYLIST_CATALOG_DEFAULT_DIR;
    mkdir(pl_dir);

    char title[128], out_path[MAX_PATH], track_path[MAX_PATH];
    for (off_t at = mhlp.body; at < mhlp.end; at = mhyp.end)
    {
        if (!rec_at(fd, at, mhlp.end, "mhyp", &mhyp, false) ||
            mhyp.body - mhyp.at < 24)
            break;

        /* Skip Master library playlist (is_master == 1) and podcast lists */
        bool is_master = mhyp.h[20] != 0;
        bool is_podcast = (mhyp.body - mhyp.at >= 44) && (mhyp.h[42] != 0);
        if (is_master || is_podcast)
            continue;

        title[0] = '\0';
        for (off_t q = mhyp.body; q < mhyp.end; q = item.end)
        {
            unsigned char tag[4];
            if (!read_at(fd, q, tag, 4))
                break;
            if (!memcmp(tag, "mhod", 4))
            {
                if (!rec_at(fd, q, mhyp.end, "mhod", &item, false) ||
                    item.body - item.at < 16)
                    break;
                if (le32(item.h + 12) == 1 && item.end - item.body >= 16)
                {
                    unsigned char hdr[16];
                    if (read_at(fd, item.body, hdr, sizeof(hdr)))
                    {
                        uint32_t bytes = le32(hdr + 4);
                        if (bytes <= (uint64_t)(item.end - item.body - 16))
                            decode_itdb_string(fd, item.body + 16, bytes, false,
                                               title, sizeof(title));
                    }
                }
            }
            else if (!memcmp(tag, "mhip", 4))
            {
                break;
            }
            else
            {
                break;
            }
        }
        if (!title[0])
            continue;

        sanitize_filename(title);
        snprintf(out_path, sizeof(out_path), "%s/%s.m3u8", pl_dir, title);
        int out_fd = open(out_path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
        if (out_fd < 0)
            continue;

        int written = 0;
        for (off_t q = mhyp.body; q < mhyp.end; q = item.end)
        {
            unsigned char tag[4];
            if (!read_at(fd, q, tag, 4))
                break;
            if (!memcmp(tag, "mhod", 4))
            {
                if (!rec_at(fd, q, mhyp.end, "mhod", &item, false))
                    break;
            }
            else if (!memcmp(tag, "mhip", 4))
            {
                if (!rec_at(fd, q, mhyp.end, "mhip", &item, false) ||
                    item.body - item.at < 28)
                    break;
                uint32_t tid = le32(item.h + 24);
                const struct itdb_track *t = find_track(tracks, track_count, tid);
                if (t && decode_itdb_string(fd, t->text, t->bytes, true,
                                            track_path, sizeof(track_path)))
                {
                    write(out_fd, track_path, strlen(track_path));
                    write(out_fd, "\n", 1);
                    written++;
                }
            }
            else
            {
                break;
            }
            yield();
        }
        close(out_fd);
        if (written > 0)
            imported++;
        else
            remove(out_path);
    }

out:
    if (tracks_handle > 0)
    {
        core_unpin(tracks_handle);
        core_free(tracks_handle);
    }
    close(fd);
    return imported;
}
