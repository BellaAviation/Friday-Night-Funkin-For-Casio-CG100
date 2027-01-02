/* FNF for the CG100 SDK. */
#include "art.h"
#include "track.h"

#include <string.h>

/* Top, width and height of each row in words.png. */
static const struct { int top, w, h; } words[] = {
    { 0, 158, 39 },
    { 39, 156, 36 },
    { 75, 224, 56 },
    { 131, 222, 52 },
    { 183, 173, 44 },
    { 227, 156, 37 },
    { 264, 172, 37 },
    { 301, 143, 30 },
    { 331, 129, 26 },
    { 357, 114, 30 },
    { 387, 103, 26 },
    { 413, 150, 30 },
    { 443, 135, 26 },
    { 469, 154, 30 },
    { 499, 139, 26 },
    { 525, 53, 16 },
    { 541, 54, 16 },
    { 557, 47, 15 },
    { 572, 54, 15 },
    { 587, 27, 15 },
    { 602, 58, 15 },
    { 617, 25, 13 },
    { 630, 34, 13 }
};

char const cg_app_name[] = "FNF";

enum { LEFT, DOWN, UP, RIGHT, DIRS };
enum { MENU, GAME, GROUPS };
enum { TITLE, MAIN, FREEPLAY, OPTIONS, CONTROLS };
enum { BROWSE, CAPTURE, RESET };
enum { CONTROLS_ROW, MOTION_ROW, LABELS_ROW, RESET_ROW, ROWS };
enum { FREE_OFF, OPT_OFF, FREE_ON, OPT_ON, HEAD_FREE, HEAD_OPT, HEAD_CTRL, FIRST_ROW };
enum { PINK = 0xf9d4, CYAN = 0x37df, INK = 0x1083, GOLD = 0xff4c };
static const int colors[DIRS] = { 0xc37c, CYAN, 0x3fe9, 0xf9e9 };
enum { COL_MENU = FIRST_ROW + 2*ROWS, COL_GAME, FIRST_DIR, ON_TAG = FIRST_DIR + DIRS, OFF_TAG };
static const char *const arrows[DIRS] = { "←", "↓", "↑", "→" };
static const char save_name[] = "FNF.CFG";

typedef struct {
    uint8_t version, motion, labels, reserved;
    uint8_t keys[GROUPS][DIRS];
} Settings;

static const Settings defaults = {
    1, 1, 1, 0, { { K_LEFT, K_DOWN, K_UP, K_RIGHT }, { K_4, K_5, K_6, K_MUL } }
};
static Settings config, saved;
static int screen, mode, choice, option, group, row;
static bool invalid_key, write_error;
static uint32_t flash[DIRS], entered;

static bool assignable(int k)
{
    return k >= 0 && k != K_BACK && k != K_EXE && k != K_OK && k != K_HOME
        && k != K_ON && k != K_AC && strcmp(key_name(k), "?") != 0;
}

static bool valid(void)
{
    if(config.version != defaults.version || config.motion > 1 || config.labels > 1)
        return false;
    for(int g = 0; g < GROUPS; g++)
        for(int i = 0; i < DIRS; i++) {
            int key = config.keys[g][i];
            if(!assignable(key))
                return false;
            for(int j = 0; j < i; j++)
                if(config.keys[g][j] == key)
                    return false;
        }
    return true;
}

static void persist(void)
{
    if(!memcmp(&config, &saved, sizeof config)) {
        write_error = false;
        return;
    }
    write_error = save_write(save_name, &config, sizeof config) != 0;
    if(!write_error)
        saved = config;
}

static void change_key(int k)
{
    uint8_t *map = config.keys[group];
    /* A key already in this column trades places with the old binding. */
    for(int i = 0; i < DIRS; i++)
        if(map[i] == k)
            map[i] = map[row];
    map[row] = k;
}

static const char *label(int k)
{
    for(int i = 0; i < DIRS; i++)
        if(k == defaults.keys[MENU][i])
            return arrows[i];
    return key_name(k);
}

static void word(int id, int x, int y)
{
    int w = words[id].w, h = words[id].h;
    art_part(x - w / 2, y - h / 2, &img_words, 0, words[id].top, w, h);
}

static void footer(const char *message)
{
    drect(0, 205, 395, 223, INK);
    text_center(198, 208, write_error ? GOLD : C_WHITE, &font_s,
        "%s", write_error ? "Save failed. Changes last until exit." : message);
}

/* Slightly skewed key caps, with a hard offset shadow. */
static void cap(int x, int y, int w, int h, int fill)
{
    int a = w / 2, b = h / 2;
    for(int pad = 3; pad >= 0; pad -= 3) {
        int xx[] = {x-a-pad+2, x+a+pad, x+a+pad-2, x-a-pad};
        int yy[] = {y-b-pad+1, y-b-pad, y+b+pad+pad/2-1, y+b+pad+pad/2};
        dpoly(xx, yy, 4, pad ? C_BLACK : fill, C_NONE);
    }
}

static void arrow(int dir, int x, int y, int radius, int color)
{
    static const int dx[] = { -10, 0, 3, 0, 9, 9, 0, 3, 0 };
    static const int dy[] = { 0, -10, -7, -4, -4, 4, 4, 7, 10 };
    /* Separate outlines keep the inner corners of a hollow arrow intact. */
    static const int stroke[3][9][2] = {
        {{-32,0},{1,-33},{15,-19},{11,-15},{29,-15},{29,15},{11,15},{15,19},{1,33}},
        {{-27,0},{1,-28},{10,-19},{2,-11},{25,-11},{25,11},{2,11},{10,19},{1,28}},
        {{-20,0},{1,-21},{3,-19},{-10,-6},{20,-6},{20,6},{-10,6},{3,19},{1,21}}
    };
    int xx[9], yy[9];
    for(int i = 0; i < 9; i++) {
        int a = dx[i] * radius / 10, b = dy[i] * radius / 10;
        if(radius >= 20) {
            int layer = radius == 31 ? 0 : radius == 27 ? 1 : 2;
            a = stroke[layer][i][0];
            b = stroke[layer][i][1];
        }
        xx[i] = x + (dir == LEFT ? a : dir == RIGHT ? -a : b);
        yy[i] = y + (dir == UP ? a : dir == DOWN ? -a : b);
    }
    dpoly(xx, yy, 9, color, color);
}

static void draw_title(uint32_t now)
{
    art_draw(0, 0, &img_title);
    /* Mask the browser's full-screen button, outside the speaker. */
    drect(380, 209, 395, 223, C_BLACK);
    if(!config.motion)
        return;
    unsigned beat = (now - entered) % 600;
    int lift = beat < 70 ? 3 : beat < 140 ? 2 : beat < 210 ? 1 : 0;
    if(lift) {
        art_part(0, 0, &img_title, 0, lift, 207, 141-lift);
        drect(0, 141-lift, 206, 140, C_BLACK);
    }
    /* Only the turquoise prompt pulses, even over the speakers. */
    if((now - entered) % 1200 >= 900) {
        for(int y = 179; y < 205; y++)
            for(int x = 28; x < 342; x++) {
                uint16_t *pixel = &gint_vram[y * DWIDTH + x];
                int r = *pixel >> 11, g = (*pixel >> 6) & 31, b = *pixel & 31;
                if(g > r + 5 && b > r + 5)
                    *pixel = (*pixel & 0xf7de) >> 1;
            }
    }
}

static void draw_main(uint32_t now)
{
    int lift = config.motion && (now - entered) < 120 ? 3 : 0;
    word(choice == 0 ? FREE_ON : FREE_OFF, 198, 78 - (choice == 0 ? lift : 0));
    word(choice == 1 ? OPT_ON : OPT_OFF, 198, 147 - (choice == 1 ? lift : 0));
    if(write_error)
        footer("");
}

static void draw_options(void)
{
    word(HEAD_OPT, 198, 23);
    for(int i = 0; i < ROWS; i++) {
        int y = 66 + i * 38;
        bool active = option == i;
        bool toggle = i == MOTION_ROW || i == LABELS_ROW;
        word(FIRST_ROW + 2*i + !active, toggle ? 164 : 198, y);
        if(toggle) {
            bool on = i == MOTION_ROW ? config.motion : config.labels;
            cap(282, y, 50, 19, on ? CYAN : PINK);
            word(on ? ON_TAG : OFF_TAG, 282, y);
        }
        if(active) {
            arrow(RIGHT, 57, y, 12, C_BLACK);
            arrow(RIGHT, 57, y, 8, PINK);
        }
    }
    footer("EXE  Select        BACK  Save and return");
}

static void draw_controls(void)
{
    word(HEAD_CTRL, 198, 21);
    for(int g = 0; g < GROUPS; g++) {
        int x = 181 + 129 * g;
        word(g == MENU ? COL_MENU : COL_GAME, x, 51);
        for(int i = 0; i < DIRS; i++) {
            int y = 78 + i * 35;
            bool active = i == row && g == group;
            bool armed = active && mode == CAPTURE;
            cap(x, y, 109, 22, active ? (armed ? CYAN : PINK) : C_WHITE);
            const char *key = armed ? "..." : label(config.keys[g][i]);
            bool big = text_width(&font_l, key) <= 99;
            text_center(x, big ? y-12 : y-9, C_BLACK, big ? &font_l : &font_m, "%s", key);
        }
    }
    for(int i = 0; i < DIRS; i++) {
        int y = 78 + i * 35;
        arrow(i, 28, y, 14, C_BLACK);
        arrow(i, 28, y, 10, colors[i]);
        word(FIRST_DIR + i, 79, y);
    }
    if(mode == CAPTURE)
        footer(invalid_key ? "Reserved key. Try another or press BACK."
                           : "Press a key to bind or swap     BACK  Cancel");
    else
        footer("EXE  Remap      AC  Reset keys      BACK  Save");
}

static void draw_test(uint32_t now)
{
    word(HEAD_FREE, 198, 30);
    int xx[] = {0, 395, 395, 0}, yy[] = {77, 64, 161, 174};
    dpoly(xx, yy, 4, INK, INK);
    for(int i = 0; i < DIRS; i++) {
        int x = 57 + 94 * i;
        bool hit = key_down(config.keys[GAME][i]) || (int32_t)(flash[i] - now) > 0;
        int y = config.labels ? 107 : 119;
        if(hit && config.motion)
            y -= 4;
        arrow(i, x, y, 31, C_BLACK);
        arrow(i, x, y, 27, hit ? C_WHITE : colors[i]);
        arrow(i, x, y, 20, hit ? colors[i] : INK);
        if(config.labels) {
            const char *key = label(config.keys[GAME][i]);
            cap(x, 149, 80, 21, hit ? colors[i] : C_WHITE);
            const font_t *font = text_width(&font_l, key) <= 76 ? &font_l :
                                 text_width(&font_m, key) <= 76 ? &font_m : &font_s;
            text_center(x, 148-text_height(font)/2, C_BLACK, font, "%s", key);
        }
    }
    footer("Press the game keys to test them      BACK  Return");
}

static void draw(uint32_t now)
{
    if(screen == TITLE) {
        draw_title(now);
        return;
    }
    art_draw(0, 0, &img_paper);
    if(mode == RESET) {
        word(FIRST_ROW + 2*RESET_ROW, 198, 36);
        cap(198, 112, 308, 80, C_WHITE);
        text_center(198, 85, C_BLACK, &font_l, "Reset all keys?");
        text_center(198, 120, INK, &font_m, "EXE  Reset       BACK  Cancel");
        footer("Both menu and game keys will be restored.");
        return;
    }
    switch(screen) {
        case MAIN: draw_main(now); break;
        case FREEPLAY: draw_test(now); break;
        case OPTIONS: draw_options(); break;
        case CONTROLS: draw_controls(); break;
    }
}

static void open_screen(int next)
{
    screen = next;
    entered = cg_ms();
    if(next == FREEPLAY)
        for(int i = 0; i < DIRS; i++)
            flash[i] = entered;
    if(next == OPTIONS)
        option = 0;
    if(next == CONTROLS)
        group = row = 0;
}

static bool handle(int k)
{
    bool select = k == K_EXE || k == K_OK;
    if(mode != BROWSE) {
        if(k == K_BACK)
            mode = BROWSE;
        else if(mode == RESET) {
            if(select) {
                memcpy(config.keys, defaults.keys, sizeof config.keys);
                mode = BROWSE;
            }
        }
        else if(assignable(k)) {
            change_key(k);
            mode = BROWSE;
        }
        else
            invalid_key = true;
        return true;
    }
    if(k == K_BACK) {
        if(screen == TITLE)
            return false;
        if(screen == CONTROLS || screen == OPTIONS)
            persist();
        open_screen(screen == MAIN ? TITLE : screen == CONTROLS ? OPTIONS : MAIN);
        return true;
    }

    uint8_t *nav = config.keys[MENU];
    int vertical = (k == nav[DOWN]) - (k == nav[UP]);
    bool horizontal = k == nav[LEFT] || k == nav[RIGHT];
    switch(screen) {
        case TITLE:
            if(select)
                open_screen(MAIN);
            break;
        case MAIN:
            if(vertical || horizontal) {
                choice ^= 1;
                entered = cg_ms();
            }
            if(select) {
                if(choice)
                    open_screen(OPTIONS);
                else if(tutorial_menu(config.keys[MENU], config.keys[GAME], config.labels, config.motion))
                    open_screen(FREEPLAY);
            }
            break;
        case OPTIONS:
            option = (option + vertical + ROWS) % ROWS;
            if(select || horizontal) {
                if(option == MOTION_ROW)
                    config.motion ^= 1;
                else if(option == LABELS_ROW)
                    config.labels ^= 1;
                else if(select && option == CONTROLS_ROW)
                    open_screen(CONTROLS);
                else if(select && option == RESET_ROW)
                    mode = RESET;
            }
            break;
        case CONTROLS:
            row = (row + vertical + DIRS) % DIRS;
            if(horizontal)
                group ^= 1;
            if(k == K_AC)
                mode = RESET;
            if(select) {
                mode = CAPTURE;
                invalid_key = false;
            }
            break;
    }
    return true;
}

int main(void)
{
    if(!cg_init())
        return 1;
    if(!art_init()) {
        cg_quit();
        return 1;
    }
    if(save_read(save_name, &config, sizeof config) != sizeof config || !valid())
        config = defaults;
    saved = config;
    open_screen(TITLE);
    while(1) {
        if(screen == FREEPLAY) {
            keys_update();
            if(key_pressed(K_BACK)) {
                open_screen(MAIN);
                continue;
            }
            uint32_t now = cg_ms();
            for(int i = 0; i < DIRS; i++)
                if(key_pressed(config.keys[GAME][i]))
                    flash[i] = now + (config.motion ? 450 : 0);
            draw(now);
            dupdate();
            cg_sleep_ms(20);
            continue;
        }
        uint32_t now = cg_ms();
        draw(now);
        dupdate();
        bool animating = config.motion && (screen == TITLE ||
                         (screen == MAIN && now - entered < 120));
        int k = animating ? key_wait_timeout(50) : key_wait();
        if(k >= 0 && !handle(k))
            break;
    }
    art_free();
    cg_quit();
    return 0;
}
