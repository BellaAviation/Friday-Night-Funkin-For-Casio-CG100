/* The same compact artwork is used in the simulator and on SH. */
#include "art.h"
#include <stdlib.h>
#include <string.h>
#include "art.inc"

/* Raw DEFLATE, with bounded reads, canonical Huffman codes and a fast
   table for short symbols. Only the loader calls this code. */
enum { FAST = 9, CODES = 288 };
typedef struct {
    uint16_t quick[1<<FAST], count[16], sorted[CODES];
} Tree;
typedef struct {
    const uint8_t *p, *end;
    uint32_t bits;
    int available;
    bool failed;
    Tree literal, distance;
} Stream;

static unsigned peek(Stream *s, int n)
{
    while(s->available < n && s->p < s->end) {
        s->bits |= (uint32_t)*s->p++ << s->available;
        s->available += 8;
    }
    return s->bits & ((1u << n)-1);
}

static unsigned take(Stream *s, int n)
{
    unsigned b = peek(s,n);
    if(n > s->available) {
        s->failed = true;
        return 0;
    }
    s->bits >>= n;
    s->available -= n;
    return b;
}

static bool tree(Tree *t, const uint8_t *lengths, int count)
{
    memset(t,0,sizeof *t);
    for(int i=0; i<count; i++)
        if(lengths[i])
            t->count[lengths[i]]++;
    int code = 0, pos = 0;
    for(int n=1; n<=15; n++) {
        code <<= 1;
        if(code + t->count[n] > (1<<n))
            return false;
        for(int i=0; i<count; i++) {
            if(lengths[i] != n) continue;
            t->sorted[pos++] = i;
            if(n <= FAST) {
                int reversed = 0;
                for(int j=0; j<n; j++)
                    reversed = 2*reversed + ((code>>j)&1);
                for(int j=reversed; j<(1<<FAST); j+=1<<n)
                    t->quick[j] = i*16+n;
            }
            code++;
        }
    }
    return true;
}

static int symbol(Stream *s, const Tree *t)
{
    unsigned hit = t->quick[peek(s,FAST)];
    if(hit) {
        take(s,hit&15);
        return hit>>4;
    }
    int code = 0, base = 0;
    for(int n=1; n<=15; n++) {
        code = code*2 + (int)take(s,1);
        if(code < t->count[n])
            return t->sorted[base+code];
        base += t->count[n];
        code -= t->count[n];
    }
    s->failed = true;
    return 0;
}

static bool tables(Stream *s, int type)
{
    uint8_t widths[CODES+32] = {0};
    if(type == 1) {
        memset(widths,8,144);
        memset(widths+144,9,112);
        memset(widths+256,7,24);
        memset(widths+280,8,8);
        memset(widths+288,5,32);
        return tree(&s->literal,widths,288) && tree(&s->distance,widths+288,32);
    }
    static const uint8_t order[] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
    int nl = take(s,5)+257;
    int nd = take(s,5)+1;
    int nc = take(s,4)+4;
    if(nl > 286) return false;
    for(int i=0; i<nc; i++)
        widths[order[i]] = take(s,3);
    if(!tree(&s->literal,widths,19)) return false;
    for(int i=0; i<nl+nd;) {
        int v = symbol(s,&s->literal), repeat = 1;
        if(s->failed) return false;
        if(v >= 16) {
            if(v == 16 && !i) return false;
            repeat = v == 16 ? 3+take(s,2) : v == 17 ? 3+take(s,3) : 11+take(s,7);
            v = v == 16 ? widths[i-1] : 0;
        }
        if(i+repeat > nl+nd) return false;
        memset(widths+i,v,repeat);
        i += repeat;
    }
    return !s->failed && widths[256] && tree(&s->literal,widths,nl)
        && tree(&s->distance,widths+nl,nd);
}

static bool blocks(Stream *s, uint8_t *out, int size)
{
    static const uint16_t base[] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,
                                    35,43,51,59,67,83,99,115,131,163,195,227,258};
    int pos = 0, last;
    do {
        last = take(s,1);
        int type = take(s,2);
        if(s->failed || type == 3) return false;
        if(!type) {
            take(s,s->available%8);
            int n = take(s,16);
            if(take(s,16) != (unsigned)(65535-n) || n > size-pos) return false;
            while(n--) out[pos++] = take(s,8);
            if(s->failed) return false;
            continue;
        }
        if(!tables(s,type)) return false;
        for(;;) {
            int code = symbol(s,&s->literal);
            if(s->failed || code > 285) return false;
            if(code == 256) break;
            if(code < 256) {
                if(pos >= size) return false;
                out[pos++] = code;
                continue;
            }
            int k = code-257;
            int n = base[k] + take(s,k<8 || k==28 ? 0 : k/4-1);
            int d = symbol(s,&s->distance);
            if(d >= 30) return false;
            int shift = d/2-1;
            int back = d < 4 ? d+1 : 1+((2+(d&1))<<shift)+(int)take(s,shift);
            if(s->failed || back > pos || n > size-pos) return false;
            while(n--) {
                out[pos] = out[pos-back];
                pos++;
            }
        }
    } while(!last);
    return pos == size && s->p == s->end && s->available < 8;
}

static bool unpack(const uint8_t *data, int len, uint8_t *dest, int size)
{
    Stream *s = calloc(1,sizeof *s);
    if(!s) return false;
    s->p = data;
    s->end = data+len;
    bool ok = blocks(s,dest,size);
    free(s);
    return ok;
}

static uint16_t rgb(const uint8_t *p)
{
    return ((unsigned)p[0]<<8) | p[1];
}

/* Indices inflate into the second half of the destination. Expanding
   forwards leaves unread indices intact, even for the last pixel. */
uint16_t *art_poses(const uint8_t *data, int size, int frames, int extra)
{
    if(size <= 512+frames) return NULL;
    int count = frames*FRAME + extra;
    uint16_t *pixels = malloc(count*sizeof *pixels);
    if(!pixels) return NULL;
    uint8_t *index = (uint8_t *)pixels+count;
    const uint8_t *refs = data+512;
    if(!unpack(refs+frames,size-512-frames,index,count)) goto invalid;
    uint16_t palette[256];
    for(int i=0; i<256; i++) palette[i] = rgb(data+2*i);
    for(int i=0; i<frames; i++) {
        if(refs[i] > i) goto invalid;
        const uint16_t *ref = pixels+refs[i]*FRAME;
        uint16_t *dest = pixels+i*FRAME;
        for(int j=0; j<FRAME; j++) {
            unsigned c = *index++;
            if(!c && refs[i] == i) goto invalid;
            dest[j] = c ? palette[c] : ref[j];
        }
    }
    for(int i=0; i<extra; i++)
        pixels[frames*FRAME+i] = palette[*index++];
    return pixels;
invalid:
    free(pixels);
    return NULL;
}

bool art_tutorial(Picture *stage)
{
    stage->pixels = art_poses(packed_stage,sizeof packed_stage,13,0);
    return stage->pixels != NULL;
}

Picture img_title = {396,224,false,NULL}, img_paper = {396,224,false,NULL};
Picture img_free = {396,201,false,NULL}, img_load = {396,224,false,NULL};
Picture img_results = {396,204,false,NULL}, img_words = {224,643,true,NULL};
Picture img_feedback = {76,162,true,NULL};
static Picture *const menus[] = {&img_title,&img_paper,&img_free,&img_load,
                                  &img_results,&img_words,&img_feedback};

void art_free(void)
{
    for(unsigned i=0; i<sizeof menus/sizeof *menus; i++) {
        free(menus[i]->pixels);
        menus[i]->pixels = NULL;
    }
}

bool art_init(void)
{
    static const uint8_t *const data[] = {packed_title,packed_paper,packed_free,
        packed_load,packed_results,packed_words,packed_feedback};
    static const int sizes[] = {sizeof packed_title,sizeof packed_paper,sizeof packed_free,
        sizeof packed_load,sizeof packed_results,sizeof packed_words,sizeof packed_feedback};
    for(unsigned i=0; i<sizeof menus/sizeof *menus; i++) {
        Picture *image = menus[i];
        int count = image->width*image->height;
        if(image == &img_title) {
            image->pixels = malloc(2*count);
            uint8_t *raw = (uint8_t *)image->pixels;
            if(raw && unpack(data[i],sizes[i],raw,2*count)) {
                for(int j=0; j<count; j++) image->pixels[j] = rgb(raw+2*j);
            }
            else goto fail;
        }
        else {
            image->pixels = art_poses(data[i],sizes[i],0,count);
            if(!image->pixels) goto fail;
        }
    }
    return true;
fail:
    art_free();
    return false;
}

void art_part(int x, int y, const Picture *img, int left, int top, int w, int h)
{
    if(x < 0) { left -= x; w += x; x = 0; }
    if(y < 0) { top -= y; h += y; y = 0; }
    if(x+w > DWIDTH) w = DWIDTH-x;
    if(y+h > DHEIGHT) h = DHEIGHT-y;
    if(w <= 0 || h <= 0 || left < 0 || top < 0 ||
       left+w > img->width || top+h > img->height) return;
    const uint16_t *p = img->pixels+top*img->width+left;
    uint16_t *dest = gint_vram+y*DWIDTH+x;
    if(!img->transparent && w == DWIDTH && w == img->width) {
        memcpy(dest,p,w*h*2);
        return;
    }
    for(int j=0; j<h; j++) {
        if(!img->transparent)
            memcpy(dest+j*DWIDTH,p+j*img->width,w*2);
        else
            for(int i=0; i<w; i++) {
                uint16_t c = p[j*img->width+i];
                if(c != 1) dest[j*DWIDTH+i] = c;
            }
    }
}

void art_draw(int x, int y, const Picture *img)
{
    art_part(x,y,img,0,0,img->width,img->height);
}
