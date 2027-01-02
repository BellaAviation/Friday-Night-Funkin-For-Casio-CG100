#include "track.h"
#include "art.h"
#include <stdlib.h>
#include <string.h>

enum {
    HEADER = 24, MAX_NOTES = 160, STAGE = 17*FRAME,
    FIXED = HEADER + 512 + STAGE + ICONS + TITLE_PIXELS
};
static const char *const path[SONGS] = {
    [BOPEEBO] = "BOPEEBO.FNF", [FRESH] = "FRESH.FNF"
};
static Note events[2*MAX_NOTES];
static uint16_t *pixels;

/* Read big-endian values bytewise, including on the SH target. */
static unsigned word(const uint8_t *p)
{
    return (unsigned)p[0] << 8 | p[1];
}

static uint32_t number(const uint8_t *p)
{
    return (uint32_t)word(p) << 16 | word(p+2);
}

static bool valid_size(int id, int size)
{
    return size >= (id == FRESH ? HEADER+12 : 2048) && size <= FIXED+8*MAX_NOTES;
}

TrackStatus track_probe(int id)
{
    int size = file_size(path[id]);
    return size < 0 ? MISSING : valid_size(id,size) ? AVAILABLE : INVALID;
}

static uint32_t checksum(const uint8_t *p, int size)
{
    /* Adler-32 excludes its own four bytes. Reduce in blocks to bound b. */
    uint32_t a = 1, b = 0;
    for(int i=0; i<size;) {
        int end = i == 0 ? 20 : i+4096;
        if(end > size) end = size;
        while(i < end) {
            a += p[i++];
            b += a;
        }
        if(i == 20) i = HEADER;
        a %= 65521;
        b %= 65521;
    }
    return b << 16 | a;
}

static TrackStatus decode(int id, Chart *chart, const uint8_t *data, int size)
{
    int demos = data[6], notes = data[7], version = data[4];
    uint32_t first = number(data+8), step = number(data+12), end = number(data+16);
    int offset = HEADER + 4*(demos+notes);
    if(memcmp(data,"FNFP",4) || data[5] != id ||
       (id == FRESH ? version != 3 : (version != 1 && version != 2)) ||
       !demos || !notes || demos > MAX_NOTES || notes > MAX_NOTES ||
       size < offset+4 || (version == 1 && size != FIXED+4*(demos+notes)) ||
       first > 10000 || step < (version == 3 ? 100u : 200u) ||
       step > 1000 || end > 300000 || checksum(data,size) != number(data+20))
        return INVALID;

    const uint8_t *p = data + HEADER;
    int last = -1;
    for(int i=0; i<demos+notes; i++,p+=4) {
        if(i == demos) last = -1;
        unsigned pos = version == 3 ? word(p) : p[0];
        unsigned lane = version == 3 ? p[3]&3 : p[1];
        unsigned hold = version == 3 ? word(p+2)>>2 : word(p+2);
        int t = first + step*pos;
        if(lane > R || t <= last || t+hold+500 > end)
            return INVALID;
        last = t + hold;
        /* Loading the shared stage must preserve Fresh's chart. */
        if(chart) events[i] = (Note){pos,lane,hold};
    }
    if(chart)
        *chart = (Chart){events,events+demos,demos,notes,first,step,end};

    if(version >= 2) {
        /* The optional final zero keeps storage files even in length. */
        unsigned length = number(p);
        unsigned left = size - offset - 4;
        if(length > left || length + (length&1) != left ||
           ((length&1) && data[size-1])) return INVALID;
        if(!length && id == FRESH)
            return NEED_STAGE;
        pixels = art_poses(p+4,length,17,ICONS+TITLE_PIXELS);
        if(!pixels) return INVALID;
    }
    else {
        /* Keep existing uncompressed v1 tracks playable after an upgrade. */
        pixels = malloc((STAGE+ICONS+TITLE_PIXELS)*sizeof *pixels);
        if(!pixels) return OUT_OF_MEMORY;
        uint16_t palette[256];
        for(int i=0; i<256; i++,p+=2)
            palette[i] = word(p);
        for(int i=0; i<STAGE+ICONS+TITLE_PIXELS; i++)
            pixels[i] = palette[p[i]];
    }
    return AVAILABLE;
}

static TrackStatus read_track(int id, Chart *chart)
{
    int size = file_size(path[id]);
    if(size < 0) return MISSING;
    if(!valid_size(id,size)) return INVALID;
    uint8_t *data = malloc(size);
    if(!data) return OUT_OF_MEMORY;
    TrackStatus status = file_read(path[id],data,size) == size
        ? decode(id,chart,data,size) : INVALID;
    free(data);
    return status;
}

TrackStatus track_load(int id, Chart *chart)
{
    TrackStatus state = read_track(id,chart);
    if(state == NEED_STAGE) {
        state = read_track(BOPEEBO,NULL);
        if(state == MISSING || state == INVALID)
            return NEED_STAGE;
    }
    return state;
}

void track_unload(void)
{
    free(pixels);
    pixels = NULL;
}

void track_pose(int pose)
{
    memcpy(gint_vram,pixels+pose*FRAME,FRAME*sizeof *pixels);
}

static void overlay(int offset, int x, int y, int w, int h)
{
    const uint16_t *src = pixels+offset;
    for(int j=0; j<h; j++) {
        uint16_t *dest = gint_vram + (y+j)*396 + x;
        for(int i=0; i<w; i++,src++)
            if(*src != 0xf81f)
                dest[i] = *src;
    }
}

void track_icons(int x)
{
    overlay(STAGE,x,168,76,32);
}

void track_title(void)
{
    overlay(STAGE+ICONS,292,8,86,21);
}
