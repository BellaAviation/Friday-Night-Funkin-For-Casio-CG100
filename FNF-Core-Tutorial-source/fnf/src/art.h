#ifndef ART_H
#define ART_H
#include "cg.h"

enum { FRAME = 396*168, ICONS = 76*32, TITLE_PIXELS = 86*21 };
typedef struct {
    int width, height;
    bool transparent;
    uint16_t *pixels;
} Picture;

extern Picture img_title, img_paper, img_words, img_free, img_load, img_results, img_feedback;
bool art_init(void);
void art_free(void);
void art_draw(int x, int y, const Picture *img);
void art_part(int x, int y, const Picture *img, int left, int top, int w, int h);

/* Return a heap-owned atlas of native RGB565 pixels, or NULL on failure. */
uint16_t *art_poses(const uint8_t *data, int size, int frames, int extra);
bool art_tutorial(Picture *stage);
#endif
