/* Shared Freeplay engine. Tutorial is always available, even without storage. */
#include "track.h"
#include "art.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static Picture img_stage = {396,13*168,false,NULL};
static const char *const names[] = {"Random", "Tutorial", "Bopeebo", "Fresh"};
enum { SICK, GOOD, BAD, SHIT, MISS, GRADES };
enum { QUIT, REPLAY, FINISHED };
enum { PINK = 0xf9b3, CYAN = 0x37df, GOLD = 0xff4c, INK = 0x1083, PANEL = 0x2966 };
static const Note coach[] = {
    {0,L,0},{4,R,0},{8,L,0},{12,R,0}, {32,U,0},{36,D,0},{40,U,0},{44,D,0},
    {64,L,0},{68,U,0},{72,D,0},{76,R,0}, {96,D,0},{98,D,0},{100,U,0},{104,D,0},{106,D,0},{108,R,0},
    {128,D,0},{129,U,0},{130,R,0},{131,U,0},{134,R,0}
};
static const Note player[] = {
    {16,L,0},{20,R,0},{24,L,0},{28,R,0}, {48,U,0},{52,D,0},{56,U,0},{60,D,0},
    {80,L,0},{84,U,0},{88,D,0},{92,R,0}, {112,D,0},{114,D,0},{116,U,0},{120,D,0},{122,D,0},{124,R,0},
    {136,D,0},{137,U,0},{138,R,0},{139,U,0},{142,R,0},
    {144,R,0},{146,D,0},{148,L,0},{150,D,0},{152,U,0},{154,R,0},{156,L,0},{158,U,0},{160,D,1080}
};
static const Chart tutorial = {
    coach, player, sizeof coach / sizeof *coach, sizeof player / sizeof *player,
    10140, 300, 60380
};
static Chart song;
static TrackStatus status[SONGS];
static bool external;
static const char *const difficulty[] = {"EASY", "NORM", "HARD"};

static const int paint[] = {0x47ef, 0x563f, 0xfe68, 0xf98a, 0xc3ff};
static const int color[] = {0xc278, 0x077f, 0x1fe4, 0xe065};
static const int points[] = {350, 200, 100, 50, -10};
static const int hp[] = {4, 3, 1, -2, -5};
static const int window[] = {200, 166, 125};
static const int lane_x[] = {30, 65, 100, 135, 230, 265, 300, 335};

typedef struct {
    int total[GRADES], score, health, combo, best, judge, judged_at, direction;
    int next, held_grade, penalty_at;
    bool holding;
} Run;
typedef struct { int version, score[3], clear[3]; } Records;
static Records records[SONGS];
static const char *const record_file[] = {NULL,"FNFTUT.SAV","FNFBO.SAV","FNFFR.SAV"};
static int level = 1, selection = 1;
static bool show_keys, animate, save_failed;
static const uint8_t *play_keys;
static Run run;

static int when(Note n)
{
    return song.first + n.step * song.step;
}

static bool confirm(int k)
{
    return k == K_EXE || k == K_OK;
}

static void footer(const char *msg)
{
    drect(0, 204, 395, 223, INK);
    text_center(198, 207, C_WHITE, &font_s, "%s", msg);
}

static void outlined(int x, int y, int c, const font_t *font, const char *s)
{
    text_center(x-1, y, C_BLACK, font, "%s", s);
    text_center(x+1, y, C_BLACK, font, "%s", s);
    text_center(x, y+1, C_BLACK, font, "%s", s);
    text_center(x, y-1, C_BLACK, font, "%s", s);
    text_center(x, y, c, font, "%s", s);
}

/* Variable-width seven-segment counters on the Freeplay and results screens. */
static void digits(int x, int y, int w, int h, int count, int number)
{
    static const uint8_t bits[] = {63,6,91,79,102,109,125,7,127,111};
    int thick = w / 4, mid = y+h/2;
    for(int i = count-1; i >= 0; --i) {
        int a = x + i * (w+2), b = a+w-1;
        int mask = bits[number%10], c = number || i == count-1 ? CYAN : 0x29af;
        number /= 10;
        drect(a,y,b,y+h-1,C_BLACK);
        if(mask & 1) drect(a+1,y,b-1,y+thick-1,c);
        if(mask & 2) drect(b-thick+1,y+1,b,mid-1,c);
        if(mask & 4) drect(b-thick+1,mid+1,b,y+h-2,c);
        if(mask & 8) drect(a+1,y+h-thick,b-1,y+h-1,c);
        if(mask & 16) drect(a,mid+1,a+thick-1,y+h-2,c);
        if(mask & 32) drect(a,y+1,a+thick-1,mid-1,c);
        if(mask & 64) drect(a+1,mid-thick/2,b-1,mid+thick/2,c);
    }
}

static void draw_select(void)
{
    static const int row_x[] = {130,141,142,129,111};
    dclear(INK);
    art_draw(0,0,&img_free);
    /* The supplied background already highlights Tutorial. Move that glow
       to the selected external track. */
    if(selection >= BOPEEBO && selection < SONGS && status[selection] == AVAILABLE) {
        for(int y=0; y<11; y++)
            for(int x=0; x<86; x++) {
                uint16_t *old = &gint_vram[(65+y)*396+145+x];
                uint16_t *active = &gint_vram[(30+35*selection+y)*396+row_x[selection]+4+x];
                *old = (*old & 0xf7de) >> 1;
                int light = (*active >> 5) & 63;
                if(light >= 16)
                    *active = light >= 30 ? 0xafff : 0x4314;
            }
    }
    if(level != 1) {
        drect(24,1,94,26,0xfecb);
        outlined(59,2,GOLD,&font_l,difficulty[level]);
    }
    drect(285,18,384,38,INK);
    Records book = {0};
    if(selection >= TUTORIAL && selection < SONGS && status[selection] == AVAILABLE)
        book = records[selection];
    digits(288,20,12,17,7,book.score[level]);
    drect(356,5,389,16,C_BLACK);
    text_center(373,4,C_WHITE,&font_s,"%d%%",book.clear[level]);
    for(int i = 0; i < 5; i++) {
        int x = row_x[i], y = 29 + i*35;
        if(i >= SONGS || (i >= BOPEEBO && status[i] != AVAILABLE)) {
            drect(x+84,y,x+94,y+8,INK);
            drect_border(x+86,y-5,x+92,y+1,C_NONE,2,0xb5b7);
            drect(x+84,y,x+94,y+7,0xb5b7);
            drect(x+88,y+2,x+90,y+5,INK);
        }
        if(selection == i)
            drect_border(x-2,y-4,x+97,y+13,C_NONE,1,CYAN);
    }
    if(selection >= SONGS)
        footer("Locked     BACK  Return");
    else if(status[selection] == MISSING)
        footer(selection == FRESH ? "Copy FRESH.FNF beside FNF.g3a" :
                                    "Copy BOPEEBO.FNF beside FNF.g3a");
    else if(status[selection] == INVALID)
        footer(selection == FRESH ? "Invalid track     Replace FRESH.FNF" :
                                    "Invalid track     Replace BOPEEBO.FNF");
    else if(status[selection] == NEED_STAGE)
        footer("Fresh needs the stage from BOPEEBO.FNF");
    else if(status[selection] == OUT_OF_MEMORY)
        footer("Low memory     BACK  Return");
    else
        footer("EXE  Play     ← →  Difficulty     AC  Key test     BACK  Return");
}

static bool loading(void)
{
    uint32_t start = cg_ms();
    if(!external && !img_stage.pixels) {
        art_draw(0,0,&img_load);
        dupdate();
        if(!art_tutorial(&img_stage)) {
            ui_message("Tutorial","Not enough memory");
            return false;
        }
    }
    if(external && !song.notes) {
        art_draw(0,0,&img_load);
        dupdate();
        status[selection] = track_load(selection,&song);
        if(status[selection] != AVAILABLE)
            return false;
    }
    for(;;) {
        keys_update();
        if(key_pressed(K_BACK))
            return false;
        int t = (int)(cg_ms()-start);
        if(t >= 1000 || key_pressed(K_EXE) || key_pressed(K_OK))
            return true;
        art_draw(0,0,&img_load);
        drect(0,217,395,221,dgetpixel(390,216));
        drect(0,217,t*395/1000,220,0xf81b);
        dupdate();
        cg_sleep_ms(24);
    }
}

static void judge(int grade, int t)
{
    run.direction = song.player[run.next].lane;
    run.next++;
    run.judge = grade;
    run.judged_at = t;
    run.total[grade]++;
    run.combo = grade == MISS ? 0 : run.combo + 1;
    if(run.combo > run.best)
        run.best = run.combo;
    run.score += points[grade];
    run.health += hp[grade];
    if(run.health > 100)
        run.health = 100;
    run.holding = false;
}

static void update(int t)
{
    int limit = window[level];
    if(run.holding) {
        Note current = song.player[run.next];
        int margin = current.hold < 270 ? current.hold/3 : 90;
        if(t >= when(current) + current.hold - margin)
            judge(run.held_grade,t);
        else if(!key_down(play_keys[current.lane]))
            judge(MISS,t);
        else
            return;
    }
    while(run.next < song.notes && t > when(song.player[run.next]) + limit)
        judge(MISS,t);
    /* On Fresh, two arrows can be closer than one timing window. Let a
       correct press for the next one recover immediately after a miss. */
    if(selection == FRESH && run.next+1 < song.notes) {
        Note next = song.player[run.next+1];
        int late = t - when(song.player[run.next]);
        if(late > 0 && abs(t-when(next)) < late && key_pressed(play_keys[next.lane]))
            judge(MISS,t);
    }
    if(run.next >= song.notes)
        return;
    Note note = song.player[run.next];
    int error = abs(t-when(note));
    if(error <= limit && key_pressed(play_keys[note.lane])) {
        int grade = error*4 <= limit ? SICK : error*2 <= limit ? GOOD :
                    error*4 <= limit*3 ? BAD : SHIT;
        if(note.hold) {
            run.holding = true;
            run.held_grade = grade;
        }
        else
            judge(grade,t);
    }
    /* Wrong inputs near a target cost points, without adding chart notes. */
    if(error <= limit && t-run.penalty_at > 100)
        for(int i = 0; i < 4; i++)
            if(i != note.lane && key_pressed(play_keys[i])) {
                run.penalty_at = t;
                run.score -= 10;
                run.health -= 2;
                run.combo = 0;
                break;
            }
}

/* Screen-space arrows. The chart advances independently of draw speed. */
static void shape(int x, int y, int lane, int r, int fill)
{
    static const int ax[] = {-15,0,5,1,14,14,1,5,0};
    static const int ay[] = {0,-15,-10,-6,-6,6,6,10,15};
    int xx[9], yy[9];
    for(int i=0; i<9; i++) {
        int a = ax[i]*r/15, b = ay[i]*r/15;
        xx[i] = x + (lane==L ? a : lane==R ? -a : b);
        yy[i] = y + (lane==U ? a : lane==D ? -a : b);
    }
    dpoly(xx,yy,9,fill,fill);
}

static void note_at(int column, int y, bool glow)
{
    int x = lane_x[column], lane = column%4;
    shape(x,y,lane,16,C_BLACK);
    shape(x,y,lane,14,glow ? color[lane] : C_WHITE);
    shape(x,y,lane,13,glow ? C_WHITE : color[lane]);
}

static int current_demo(int t)
{
    int i = song.demos-1;
    while(i >= 0 && t < when(song.coach[i]))
        i--;
    return i;
}

static void stage(int t, int demo)
{
    int beat = (t+60)%((selection == FRESH ? 4 : 2)*song.step);
    int phase = animate ? (beat<120 ? 1 : beat<240 ? 12 : 0) : 0;
    int pose = phase;
    if(external) {
        if(t < (selection == FRESH ? 380 : 500)) {
            int count = selection == FRESH ? 500 : 600;
            track_pose(t < -count ? 14 : t < 0 ? 15 : 16);
            return;
        }
        /* The camera follows the most recent singer between phrases. */
        if(demo >= 0 && (!run.next || when(song.coach[demo]) > when(song.player[run.next-1]))) {
            Note cue = song.coach[demo];
            pose = t-when(cue) < cue.hold+380 ? 7+cue.lane : 11;
        }
        else if(animate && run.combo && (run.next == song.notes ||
                when(song.player[run.next])-t > 1350) && t-run.judged_at < 950)
            pose = 13;
        if(t-run.judged_at < 330)
            pose = run.judge == MISS ? 6 : 2+run.direction;
        if(run.holding)
            pose = 2+song.player[run.next].lane;
        track_pose(pose);
        if(animate && beat < 100)
            drect(0,166,395,167,0xefff);
        return;
    }
    bool teaching = demo >= 0 && t-when(song.coach[demo]) < 1200
        && (run.next >= song.notes || t < when(song.player[run.next])-100);
    if(teaching)
        pose = 7 + song.coach[demo].lane;
    if(t < 590)
        pose = 11;
    if(t-run.judged_at < 520)
        pose = run.judge == MISS ? 6 : 2+run.direction;
    if(run.holding)
        pose = 2+song.player[run.next].lane;
    art_part(0,0,&img_stage,0,pose*168,396,168);
    if(pose == 11)
        art_part(382,126,&img_stage,365,11*168+126,14,22);
    /* All poses use the same dim receptors until a note is hit. */
    art_part(210,0,&img_stage,210,0,146,30);
    if(animate && beat < 100)
        drect(0,166,395,167,0xefff);
}

/* Short lane-colored sparks on the fastest chart. Keep the targets clear. */
static void fresh_sparks(int age)
{
    static const int offsets[][2] = {{-9,3},{-7,7},{-4,9},{3,9},{7,7},{9,2}};
    int x = lane_x[4+run.direction], r = 16 + age/9;
    for(int i=0; i<6; i++) {
        int a = x+offsets[i][0]*r/10, b = 13+offsets[i][1]*r/10;
        int w = age < 80 ? 2 : 1;
        drect(a-w,b-w,a+w,b+w,color[run.direction]);
        dpixel(a,b,C_WHITE);
    }
}

static void draw_chart(int t, int demo)
{
    if(selection == FRESH && animate && run.next && run.judge == SICK &&
       t-run.judged_at < 165)
        fresh_sparks(t-run.judged_at);
    for(int i=0; i<4; i++) {
        if(show_keys) {
            const char *s = key_name(play_keys[i]);
            char short_name[5];
            if(text_width(&font_s,s)>31) {
                memcpy(short_name,s,3);
                short_name[3] = 0;
                s = short_name;
            }
            outlined(lane_x[i+4],31,C_WHITE,&font_s,s);
        }
        if(key_down(play_keys[i]))
            note_at(i+4,13,true);
    }
    int speed = selection == FRESH ? 218 : external ? 164 : 137;
    for(int team=0;team<2;team++) {
        const Note *chart = team ? song.player : song.coach;
        int count = team ? song.notes : song.demos;
        int first = team ? run.next : (demo < 0 ? 0 : demo);
        for(int i=count-1; i>=first; i--) {
            Note n = chart[i];
            int dt = when(n)-t;
            if(dt > 1360 || (!team && dt < -n.hold-155))
                continue;
            int y = 13 + (dt > 0 ? dt*speed/1000 : 0);
            int column = n.lane + 4*team;
            if(n.hold) {
                int x = lane_x[column], bottom = 13+(dt+n.hold)*speed/1000;
                if(bottom > 167) bottom = 167;
                if(bottom > y) {
                    drect(x-5,y,x+5,bottom,C_WHITE);
                    drect(x-4,y,x+4,bottom,color[n.lane]);
                }
            }
            if(y < 185)
                note_at(column,y,team ? run.holding && i == run.next : dt <= 0);
        }
    }
}

static void draw_hud(int t)
{
    drect(0,168,395,223,INK);
    int divider = 300 - run.health*2;
    drect(96,179,299,188,C_BLACK);
    drect(98,181,297,186,0xeff0);
    if(divider>98)
        drect(98,181,divider-1,186,0xe822);
    if(external)
        track_icons(divider-38);
    else
        art_part(divider-38,168,&img_feedback,0,130,76,32);
    text(9,176,GOLD,&font_s,"%d / %d",run.next,song.notes);
    text_right(387,176,C_WHITE,&font_s,"%d combo",run.combo);
    text(9,201,C_WHITE,&font_m,"Score %d",run.score);
    text_center(198,202,CYAN,&font_s,"%s",names[selection]);
    text_right(387,201,C_WHITE,&font_m,"Misses %d",run.total[MISS]);
    drect(0,221,395,223,0x4229);
    if(t >= 0) drect(0,221,t*395/song.end,223,CYAN);
}

static void draw_game(int t)
{
    int demo = current_demo(t);
    stage(t,demo);
    if(!external && t < 550)
        outlined(198,70,paint[SICK],&font_l,"GO!");
    else if(!external && t < 4400)
        outlined(114,102,C_WHITE,&font_m,"Watch the left side");
    else if(!external && t < 8600)
        outlined(114,102,C_WHITE,&font_m,"Play on the right");
    else if(run.holding)
        outlined(156,64,CYAN,&font_l,"HOLD");
    else if(run.next && t-run.judged_at < 490) {
        int y = 54 + (animate ? (t-run.judged_at)/48 : 0);
        art_part(127,y,&img_feedback,0,run.judge*26,76,26);
        if(run.combo > 1) {
            char n[8];
            snprintf(n,sizeof n,"%03d",run.combo);
            outlined(165,y+27,C_WHITE,&font_m,n);
        }
    }
    draw_chart(t,demo);
    draw_hud(t);
}

static int percent(void)
{
    return (run.total[SICK]+run.total[GOOD])*100/song.notes;
}

static void save_record(void)
{
    Records *book = &records[selection];
    if(run.score <= book->score[level] && percent() <= book->clear[level])
        return;
    if(run.score > book->score[level])
        book->score[level] = run.score;
    if(percent() > book->clear[level])
        book->clear[level] = percent();
    save_failed = save_write(record_file[selection],book,sizeof *book) != 0;
}

/* Compact, slanted block figures to match the results lettering. */
static void figure(int x, int y, int n, int scale, int color)
{
    static const uint8_t rows[10][7] = {
        {31,31,27,27,27,31,31},{14,30,30,6,6,6,6},
        {31,31,3,31,24,31,31},{31,31,3,15,3,31,31},
        {27,27,27,31,31,3,3},{31,31,24,31,3,31,31},
        {31,31,24,31,27,31,31},{31,31,3,6,6,12,12},
        {31,31,27,31,27,31,31},{31,31,27,31,3,31,31}
    };
    for(int pad=1;pad>=0;pad--)
        for(int r=0;r<7;r++)
            for(int col=0;col<5;col++)
                if(rows[n][r] & (16>>col)) {
                    int a = x+col*scale+(6-r)*scale/6, b = y+r*scale;
                    drect(a-pad,b-pad,a+scale-1+pad,b+scale-1+pad,pad?C_BLACK:color);
                }
}

/* Stepped lettering from the Fresh result banner, drawn at double size. */
static void fresh_title(void)
{
    static const uint8_t letters[5][6] = {
        {31,16,30,16,16,16}, {0,0,30,17,16,16}, {0,31,17,31,16,31},
        {0,31,16,31,1,31}, {16,16,30,17,17,17}
    };
    for(int pad=1; pad>=0; pad--)
        for(int i=0; i<5; i++)
            for(int row=0; row<6; row++)
                for(int col=0; col<5; col++)
                    if(letters[i][row] & (16>>col)) {
                        int x = 300+13*i+2*col, y = 14-i+2*row;
                        drect(x-pad,y-pad,x+1+pad,y+1+pad,pad ? 0xe3e6 : 0xfffe);
                    }
}

static void results(void)
{
    art_draw(0,0,&img_results);
    /* Restore the blank counter areas before drawing this run's values. */
    int base = dgetpixel(108,61);
    drect(112,24,144,60,base);
    drect(68,61,101,80,base);
    drect(61,81,96,97,base);
    drect(50,98,82,115,base);
    drect(51,116,83,134,base);
    for(int i=0;i<7;i++) {
        int amount = i==0 ? song.notes : i==1 ? run.best : run.total[i-2];
        int y = 26+i*18, c = i<2 ? C_WHITE : paint[i-2];
        if(amount>=100)
            figure(100,y,amount/100,2,c);
        if(amount>=10)
            figure(114,y,amount/10%10,2,c);
        figure(128,y,amount%10,2,c);
    }
    int yellow = dgetpixel(216,106);
    if(external) {
        drect(288,5,395,30,dgetpixel(285,20));
        if(selection == FRESH)
            fresh_title();
        else
            track_title();
    }
    drect(240,91,344,125,yellow);
    int p = percent();
    int x = p==100 ? 244 : p>=10 ? 256 : 268;
    if(p==100) {
        figure(x,94,1,4,C_WHITE);
        x+=25;
    }
    if(p>=10) {
        figure(x,94,p/10%10,4,C_WHITE);
        x+=25;
    }
    figure(x,94,p%10,4,C_WHITE);
    outlined(x+37,96,C_WHITE,&font_l,"%");
    drect(6,172,233,203,PANEL);
    digits(23,175,21,25,9,run.score>0 ? run.score : 0);
    if(level != 1) {
        drect(169,15,246,37,yellow);
        outlined(207,17,C_WHITE,&font_m,difficulty[level]);
    }
    footer(save_failed ? "Score save failed     BACK  Freeplay" :
                         "EXE  Replay       BACK  Freeplay");
    dupdate();
}

static int pause_game(bool over)
{
    drect_border(63,58,332,147,INK,3,C_BLACK);
    text_center(198,70,over ? PINK : CYAN,&font_l,"%s",over ? "GAME OVER" : "PAUSED");
    text_center(198,105,C_WHITE,&font_m,"%s",over ? "EXE  Retry" : "EXE  Resume     AC  Retry");
    text_center(198,127,C_WHITE,&font_s,"BACK  Freeplay");
    dupdate();
    while(1) {
        int k = key_wait();
        if(k == K_BACK) return QUIT;
        if(k == K_AC) return REPLAY;
        if(confirm(k)) return over ? REPLAY : FINISHED;
    }
}

static int play(void)
{
    if(!loading())
        return QUIT;
    memset(&run,0,sizeof run);
    run.health = 50;
    run.judged_at = -3000;
    save_failed = false;
    uint32_t start = cg_ms();
    while(1) {
        keys_update();
        int elapsed = (int)(cg_ms()-start);
        int t = elapsed - (selection == FRESH ? 1000 : external ? 1200 : 0);
        if(key_pressed(K_BACK))
            return QUIT;
        if(key_pressed(K_EXE) || key_pressed(K_OK)) {
            int action = pause_game(false);
            if(action != FINISHED)
                return action;
            start = cg_ms()-elapsed;
            continue;
        }
        update(t);
        if(run.health <= 0) {
            run.health = 0;
            draw_game(t);
            return pause_game(true);
        }
        if(t >= song.end)
            break;
        draw_game(t);
        dupdate();
        cg_sleep_ms(12);
    }
    save_record();
    results();
    while(1) {
        int k = key_wait();
        if(k == K_BACK) return QUIT;
        if(confirm(k)) return REPLAY;
    }
}

bool tutorial_menu(const uint8_t *nav, const uint8_t *keys, bool labels, bool motion)
{
    show_keys = labels;
    animate = motion;
    play_keys = keys;
    status[RANDOM] = status[TUTORIAL] = AVAILABLE;
    for(int i=TUTORIAL; i<SONGS; i++) {
        if(i >= BOPEEBO)
            status[i] = track_probe(i);
        Records *book = &records[i];
        if(save_read(record_file[i],book,sizeof *book) != sizeof *book || book->version != 1) {
            memset(book,0,sizeof *book);
            book->version = 1;
        }
    }
    selection = TUTORIAL;
    for(;;) {
        draw_select();
        dupdate();
        int k = key_wait();
        if(k == K_BACK) return false;
        if(k == K_AC) return true;
        if(k == nav[D]) selection = (selection+1)%5;
        if(k == nav[U]) selection = (selection+4)%5;
        if(k == nav[L]) level = (level+2)%3;
        if(k == nav[R]) level = (level+1)%3;
        if(confirm(k) && selection < SONGS) {
            if(selection == RANDOM) {
                int available[SONGS], count = 0;
                for(int i=TUTORIAL; i<SONGS; i++)
                    if(status[i] == AVAILABLE)
                        available[count++] = i;
                selection = available[(cg_ms()/16)%count];
            }
            external = selection >= BOPEEBO;
            if(status[selection] != AVAILABLE)
                continue;
            song = external ? (Chart){0} : tutorial;
            while(play() == REPLAY) {
                /* Reuse loaded poses and chart until leaving the round. */
            }
            if(external)
                track_unload();
            else {
                free(img_stage.pixels);
                img_stage.pixels = NULL;
            }
        }
    }
}
