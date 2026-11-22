/* Execute the redesigned Settings entry and real MP3 mixer in the ARM ELF. */
#define D35_STOCK_MENU_ENTRY menu_fixture_main
#include "check-stock-shell-menu.c"
#include <dirent.h>
#include <pthread.h>
#include <ctype.h>
#include <setjmp.h>

enum { DOWN=0x40, UP=0x10, LEFT=0x80, RIGHT=0x20, A=0x2000, B=0x4000 };
static const unsigned *keys;
static size_t key_count, key_index;
static unsigned backlight_calls, duty, applied_volume, mixer_blocks, nonzero_blocks, frames;
static bool timer_fail, brightness, reset_seen, picker_seen, scroll_seen, factory_seen;
static bool brightness_error, corrupt_seen;
static bool real_font;
static bool classic_case, stock_options, classic_changing;
static unsigned stock_settings_visits;
static bool review;
static const char *capture_base="settings";
static void capture_pause_review(void);
static void capture_exit_review(void);

static void capture_search_caret(void)
{
    /* The stock search config uses (328,68)-(608,104), with the letters at size 24. */
    enum { X=330, Y=68, FIELD_BOTTOM=104, FONT_SIZE=24, WIDTH=640 };
    unsigned *clip=(unsigned *)0x19bac4;
    unsigned saved_clip[4];
    memcpy(saved_clip,clip,sizeof(saved_clip));
    clip[0]=328; clip[1]=Y; clip[2]=608; clip[3]=FIELD_BOTTOM;
    *(uint8_t *)0x199d58=FONT_SIZE;
    uint16_t before[(FIELD_BOTTOM-Y)*WIDTH];
    memcpy(before,settings+Y*WIDTH,sizeof(before));

    typedef int (*draw_label)(uint16_t *,int,int,int,unsigned,const char *);
    draw_label label=(void *)0x85c94, caret=(void *)target(0x99b2c);
    int end=label(settings,X,Y,FONT_SIZE,0x630c,"STAR FOX");
    assert(end>X && end+6<608);
    unsigned text_top=FIELD_BOTTOM, text_bottom=Y;
    for(unsigned row=Y;row<FIELD_BOTTOM;++row)
        for(int x=X;x<end;++x)
            if(settings[row*WIDTH+x]!=before[(row-Y)*WIDTH+x]) {
                if(row<text_top) text_top=row;
                text_bottom=row;
            }
    assert(text_bottom>text_top);
    memcpy(before,settings+Y*WIDTH,sizeof(before));

    /* The stock loop sets a six-column clip beginning at the text's right edge. */
    clip[0]=end; clip[2]=end+6;
    assert(caret(settings,end+2,Y,26,0x421f,"]")==end+3);
    unsigned caret_top=FIELD_BOTTOM, caret_bottom=Y;
    for(unsigned row=Y;row<FIELD_BOTTOM;++row)
        for(int x=end;x<end+6;++x)
            if(settings[row*WIDTH+x]!=before[(row-Y)*WIDTH+x]) {
                assert(x==end+2);
                if(row<caret_top) caret_top=row;
                caret_bottom=row;
            }
    assert(caret_top<text_top && caret_bottom>text_bottom);
    unsigned above=text_top-caret_top, below=caret_bottom-text_bottom;
    assert(above>below && above<=7 && below<=4);
    settings_snapshot("search-caret.rgb565");
    memcpy(clip,saved_clip,sizeof(saved_clip));
    puts("PASS search caret extends above and below the vendor text within the blink strip");
}

static void capture_list_review(void)
{
    const char *const names[]={"menu.raw","search.raw"};
    int (*load)(void **,const char *)=(void *)0x82aa8;
    for(unsigned i=0;i<2;++i) {
        void *art=NULL;
        assert(load(&art,names[i]) && art);
        unsigned offset=*(unsigned *)art;
        assert(*(unsigned *)0x19bc0c>=offset+sizeof(settings));
        memcpy(settings,(const unsigned char *)art+offset,sizeof(settings));
        free(art);
        settings_snapshot(i==0?"game-list.rgb565":"search-list.rgb565");
    }
    capture_search_caret();
    puts("PASS launcher resource loader displays the New game list and search artwork");
}
static unsigned simulated_exit;
static uint16_t *controls_canvas;
static unsigned controls_updates,controls_saves;

static void *controls_alloc(size_t bytes)
{
    assert(!controls_canvas && bytes==sizeof(settings));
    return controls_canvas=malloc(bytes);
}

static void check_classic_counter(void)
{
    /* Use the clear, format and font routines used by the stock NES list.
     * The rectangle, size and color are mui_LoadConfig's English defaults. */
    unsigned *ui=(unsigned *)0x1998d8;
    void *art=NULL;
    int (*load)(void **,const char *)=(void *)0x82aa8;
    assert(load(&art,"menu.raw") && art);
    uint16_t *base=(uint16_t *)((char *)art+*(unsigned *)art);
    ui[0x28/4]=(uintptr_t)art;
    ui[0xbc/4]=510; ui[0xc0/4]=14; ui[0xc4/4]=630; ui[0xc8/4]=54;
    ui[0xcc/4]=24; ui[0xd0/4]=0xffff; ui[0x13c/4]=8;
    const unsigned pages[]={1,3,123};
    for(unsigned i=0;i<3;++i) {
        memcpy(settings,base,sizeof(settings));
        ui[0x14/4]=i==2?8*98:0;
        ui[0x18/4]=0; ui[0x24/4]=8*pages[i];
        ((void (*)(void))0x85e2c)();
        unsigned first=480,last=0,ink=0;
        for(unsigned y=14;y<54;++y) for(unsigned x=510;x<630;++x)
            if(settings[y*640+x]!=base[y*640+x]) {
                if(y<first) first=y;
                if(y>last) last=y;
                ++ink;
            }
        assert(ink>30 && first>25);
        capture_base="classic-count";
        ((void (*)(const void *,unsigned,unsigned,size_t))0xa6658)(settings,640,480,1280);
        char path[1024];
        snprintf(path,sizeof(path),"%s/classic-count-%02u.rgb565",work,frames-1);
        size_t bytes;
        uint16_t *shown=(uint16_t *)read_data(path,&bytes);
        assert(bytes==sizeof(settings));
        assert(!memcmp(shown+26*640,settings+26*640,(480-26)*640*2));
        assert(memcmp(shown,settings,26*640*2));
        free(shown);
        printf("PASS stock page counter %u/%u occupies rows %u-%u below the battery\n",
               i==2?99:1,pages[i],first,last);
    }
    ui[0x28/4]=0;
    free(art);
}

static void controls_free(void *pixels)
{
    assert(controls_canvas && controls_canvas==pixels);
    free(pixels);
    controls_canvas=NULL;
}

static void controls_update(const unsigned *mapping,unsigned bits)
{
    assert(mapping==(const unsigned *)0x1bb770 && mapping[2]==0x10008 && bits==8);
    ++controls_updates;
}

static void controls_save(const char *name)
{
    assert(!strcmp(name,"default") && *(unsigned *)0x1bb778==0x10008);
    ++controls_saves;
}
static int stock_exit_fixture(void)
{
    /* Stock Save State clears pause_ret before returning success. */
    *(unsigned *)0x1b9ce8=0;
    return (int)simulated_exit;
}

static int exercise_exit_actions(void)
{
    void (*draw)(uint16_t *,unsigned,unsigned,size_t)=(void *)target(0x92574);
    unsigned (*poll)(void)=(void *)target(0x92590);
    draw(settings,640,480,1280);
    /* The A used to open Exit stays down for the first poll. */
    static const unsigned presses[]={A,0,LEFT,A,0,RIGHT,A,0,RIGHT,RIGHT,A,0,LEFT,B};
    keys=presses;
    const unsigned expected[]={0,0,0,UP,0,0,DOWN,0,0,0,A,0,0,UP};
    key_count=sizeof(expected)/sizeof(*expected); key_index=0;
    for(unsigned i=0;i<key_count;++i) assert(poll()==expected[i]);
    return stock_exit_fixture();
}

static void classic_dialog(void)
{
    ++stock_settings_visits;
    void *art=NULL;
    int (*load)(void **,const char *)=(void *)0x82aa8;
    assert(load(&art,"setting.raw") && art);
    size_t bytes;
    char path[1024];
    assert(snprintf(path,sizeof(path),"%s/factory-setting.raw",work)<(int)sizeof(path));
    void *original=read_data(path,&bytes);
    assert(*(unsigned *)0x19bc0c==bytes && !memcmp(art,original,bytes));
    unsigned offset=*(unsigned *)art;
    assert(offset+sizeof(settings)<=bytes);
    memcpy(settings,(unsigned char *)art+offset,sizeof(settings));
    free(original);
    free(art);
    void (*present)(uint16_t *,unsigned,unsigned,size_t)=(void *)target(0x8e2c8);
    present(settings,640,480,1280);
    if(stock_options) {
        unsigned (*poll)(void)=(void *)target(0x8e30c);
        assert(poll()==B);
    }
}

static int test_text(uint16_t *frame,int x,int y,int height,unsigned color,const char *text)
{
    assert(frame==settings && x>=0 && x<640 && y>=0 && y+29<480);
    if(!strcmp(text,"Brightness")) { brightness=true; assert(height==26); }
    if(!strcmp(text,"Restore factory settings")) { reset_seen=true; scroll_seen=frames>5; }
    if(!strcmp(text,"Reset launcher preferences?")) factory_seen=true;
    if(!strcmp(text,"Tiny track.MP3")) picker_seen=true;
    if(!strcmp(text,"Backlight control unavailable")) brightness_error=true;
    if(!strcmp(text,"Could not open or save this track")) corrupt_seen=true;
    frame[(y+29)*640+x]=(uint16_t)color;
    return x+10;
}

static void test_frame(const void *pixels,unsigned w,unsigned h,size_t pitch)
{
    assert(w==640 && h==480 && pitch==1280 && (pixels==settings || pixels==controls_canvas));
    uint16_t *canvas=(uint16_t *)pixels;
    uint16_t header[640*53];
    memcpy(header,pixels,sizeof(header));
    ((void (*)(uint16_t *,unsigned))0x13e30)(canvas,640);
    ((void (*)(uint16_t *,unsigned))target(0x13fc0))(canvas,640);
    assert(!memcmp(header,pixels,sizeof(header)));
    if(real_font) {
        char path[1024];
        assert(snprintf(path,sizeof(path),"%s/%s-%02u.rgb565",work,capture_base,frames)<(int)sizeof(path));
        FILE *f=fopen(path,"wb");
        assert(f && fwrite(pixels,sizeof(settings),1,f)==1 && !fclose(f));
    }
    ++frames;
}

static unsigned test_joy(void)
{
    if(classic_changing) { classic_changing=false; return 8; }
    assert(key_index<key_count);
    unsigned key=keys[key_index++];
    *(unsigned *)0x1b9b50=key;
    return key;
}

static int timer_open(const char *name,int mode)
{
    assert(!strcmp(name,"/dev/timer0") && mode==2);
    return 318;
}

static int pwm(int fd,unsigned request,const unsigned *args)
{
    assert(fd==318 && request==0x40185400 && args[0]==1 && args[1]==10000);
    assert(args[2]==0 && args[3]==3 && args[5]==0);
    ++backlight_calls;
    duty=args[4];
    return timer_fail?-1:0;
}

static void volume(int step)
{ applied_volume=(unsigned)step; }

static void capture_audio(const int16_t *data,unsigned count)
{
    assert(count==735);
    ++mixer_blocks;
    for(unsigned i=0;i<count*2;++i)
        if(data[i]) { ++nonzero_blocks; break; }
}

static void drive(const unsigned *sequence,size_t count)
{
    keys=sequence; key_count=count; key_index=0;
    *(unsigned *)0x1b9b50=0;
    ((void (*)(void))target(0x984dc))();
    assert(key_index==count);
}

static void file_contents(const char *relative,const char *contains)
{
    char path[1024];
    assert(snprintf(path,sizeof(path),"%s/%s",work,relative)<(int)sizeof(path));
    size_t n;
    unsigned char *data=read_data(path,&n);
    char *line=malloc(n+1);
    assert(line);
    memcpy(line,data,n); line[n]=0;
    assert(strstr(line,contains));
    free(line); free(data);
}

static void route(void)
{
    const unsigned first[]={0,LEFT,B};
    drive(first,sizeof(first)/sizeof(*first));
    assert(brightness && duty==50 && backlight_calls==1 && *(int *)0x199ee0==1);
    file_contents("setting.xml","brightness=\"1\"");
    file_contents("setting.xml","language=\"1\"");
    timer_fail=true;
    const unsigned fail[]={0,RIGHT,B};
    drive(fail,sizeof(fail)/sizeof(*fail));
    assert(brightness_error && *(int *)0x199ee0==1);
    file_contents("setting.xml","brightness=\"1\"");
    timer_fail=false;
    ((void (*)(int))target(0x81ee4))(0);
    assert(duty==30);
    ((void (*)(int))target(0x81ee4))(99);
    assert(duty==30);
    puts("PASS brightness updates timer0 with checked duty and saves only successful settings");
    const unsigned change_volume[]={0,DOWN,DOWN,DOWN,LEFT,B};
    *(int *)0x1998dc=9;
    drive(change_volume,sizeof(change_volume)/sizeof(*change_volume));
    assert(applied_volume==8 && *(int *)0x1998dc==8 && backlight_calls==3);
    file_contents("setting.xml","volume=\"8\"");
    puts("PASS Sound volume uses its own setting and leaves the backlight alone");
    const unsigned scroll[]={0,DOWN,DOWN,DOWN,DOWN,DOWN,DOWN,DOWN,A,0,B,B};
    drive(scroll,sizeof(scroll)/sizeof(*scroll));
    assert(scroll_seen && reset_seen && factory_seen);
    puts("PASS five full-size rows scroll to factory reset and B cancels");
    /* The false .mp3 sorts first. A real file must work after the rejected choice. */
    const unsigned select[]={0,DOWN,DOWN,DOWN,DOWN,A,0,DOWN,DOWN,A,0,DOWN,A,0,B};
    drive(select,sizeof(select)/sizeof(*select));
    assert(picker_seen && corrupt_seen);
    file_contents("d35-launcher1/d35-music.cfg","MTiny track.MP3");
    void (*mix)(void)=(void *)target(0x8918c);
    for(unsigned i=0;i<1100;++i) mix();
    assert(mixer_blocks==1100 && nonzero_blocks>1000);
    ((void (*)(unsigned))target(0x87754))(0);
    nonzero_blocks=0;
    mix();
    assert(nonzero_blocks==0);
    ((void (*)(unsigned,const struct sound *))target(0x87b80))(0,NULL);
    for(unsigned i=0;i<12;++i) mix();
    assert(nonzero_blocks>0);
    const unsigned mute[]={0,DOWN,DOWN,DOWN,DOWN,A,0,UP,UP,A,0,B};
    drive(mute,sizeof(mute)/sizeof(*mute));
    file_contents("d35-launcher1/d35-music.cfg","O");
    nonzero_blocks=0;
    for(unsigned i=0;i<16;++i) mix(); /* Let the navigation cue finish on channel 1. */
    nonzero_blocks=0;
    mix();
    assert(nonzero_blocks==0);
    const unsigned builtin[]={0,DOWN,DOWN,DOWN,DOWN,A,0,UP,A,0,B};
    drive(builtin,sizeof(builtin)/sizeof(*builtin));
    for(unsigned i=0;i<12;++i) mix();
    assert(nonzero_blocks>0);
    puts("PASS custom MP3 picker, invalid file, loop, game close/resume, Off and bundled playback");
}

#ifdef D35_POWER_FIXTURE
#include "check-stock-shell-power.h"
#endif
int main(int argc,char **argv)
{
    assert(argc==3 || argc==4);
    classic_case=argc==4 && !strcmp(argv[3],"classic");
    review=argc==4 && !strcmp(argv[3],"review");
    real_font=argc==4;
    work=argv[2];
    map_vendor(argv[1]);
    patch(0x11ce0,(uintptr_t)fopen); patch(0x11f20,(uintptr_t)fclose);
    patch(0x11b84,(uintptr_t)fseek); patch(0x11e84,(uintptr_t)ftell);
    patch(0x11ddc,(uintptr_t)fread); patch(0x11eb4,(uintptr_t)fwrite);
    patch(0x11fb0,(uintptr_t)fflush); patch(0x11df4,(uintptr_t)fileno);
    patch(0x11b18,(uintptr_t)fsync); patch(0x11ed8,(uintptr_t)malloc);
    patch(0x11b6c,(uintptr_t)free); patch(0x11c8c,(uintptr_t)memset);
    patch(0x11ecc,(uintptr_t)memcpy); patch(0x11d28,(uintptr_t)memmove);
    patch(0x11f74,(uintptr_t)strcmp); patch(0x11fc8,(uintptr_t)memcmp);
    patch(0x11e78,(uintptr_t)calloc); patch(0x11ee4,(uintptr_t)strlen);
    patch(0x11d64,(uintptr_t)strcpy); patch(0x11be4,(uintptr_t)quiet);
    patch(0x11c20,(uintptr_t)puts); patch(0x11f08,(uintptr_t)usleep);
    patch(0x11ca4,(uintptr_t)opendir); patch(0x11b78,(uintptr_t)readdir);
    patch(0x11bcc,(uintptr_t)closedir);
    patch(0x11d58,(uintptr_t)realloc);
    patch(0x11e18,(uintptr_t)putc); patch(0x11e30,(uintptr_t)getc);
    patch(0x11d10,(uintptr_t)pthread_once);
    patch(0x11de8,(uintptr_t)pthread_getspecific);
    patch(0x11ef0,(uintptr_t)pthread_setspecific);
    patch(0x11e54,(uintptr_t)pthread_key_create);
    patch(0x11e6c,(uintptr_t)__ctype_b_loc);
    patch(0x12064,(uintptr_t)strdup);
    patch(0x12040,(uintptr_t)strchr);
    patch(0x11ba8,(uintptr_t)strncmp);
    patch(0x11e3c,(uintptr_t)strstr);
    patch(0x11f38,(uintptr_t)sprintf);
    patch(0x11b60,(uintptr_t)strtol); patch(0x11bfc,(uintptr_t)stpcpy);
    patch(0x11db8,(uintptr_t)rewind);
    patch(0x11b48,(uintptr_t)fixed_time);
    patch(0x11fbc,(uintptr_t)_setjmp);
    patch(0x11ec0,(uintptr_t)longjmp);
    patch(0x80bec,(uintptr_t)path); patch(0x12010,(uintptr_t)find);
    patch(0x157c8,(uintptr_t)gpio);
#ifndef D35_POWER_FIXTURE
    patch(0x86368,(uintptr_t)test_joy);
#endif
    if(!real_font) patch(0x85c94,(uintptr_t)test_text);
    *(uintptr_t *)0x1be388=(uintptr_t)test_frame;
    patch(0x11da0,(uintptr_t)timer_open); patch(0x11d40,(uintptr_t)pwm);
    patch(0x1258c,(uintptr_t)volume);
    patch(0xa695c,(uintptr_t)capture_audio);
    *(void **)0x1b81a8=&driver;
    *(void **)0x199910=settings;
    *(unsigned *)0x199914=640;
    *(unsigned *)0x199918=480;
    *(int *)0x199ee0=2;
    *(int *)0x19958c=-1;
    *(unsigned *)0x1998d8=1;
    if(argc==4 && !strcmp(argv[3],"saved-settings")) {
        /* Reload the XML with the pinned ELF's real mui_LoadSetting. */
        *(int *)0x1998dc=0;
        *(int *)0x1b9b4c=0;
        ((void (*)(void))target(0x98174))();
        assert(*(int *)0x1998dc==6 && applied_volume==6 && *(int *)0x1b9b4c==6);
        assert(*(int *)0x199ee0==3 && *(unsigned *)0x1998d8==1);
        *(int *)0x199ee0=1;
        ((void (*)(void))target(0x8e798))();
        ((void (*)(int))target(0x12644))(7);
        *(int *)0x199ee0=*(int *)0x1998dc=0;
        ((void (*)(void))target(0x98174))();
        assert(*(int *)0x199ee0==1 && *(int *)0x1998dc==7 && applied_volume==7);
        file_contents("setting.xml","language=\"1\"");
        file_contents("setting.xml","autorestore");
        puts("PASS Classic brightness and hardware volume survive a fresh stock XML load");
        return 0;
    }
    if(real_font) {
        patch(0x81da0,(uintptr_t)load_stock_settings);
        static char locale_def[11][64];
        const char *const suffixes[]={"cn","en","de","es","fr","il","jp","ko","pt","br","ru"};
        for(unsigned i=0;i<11;++i) {
            snprintf(locale_def[i]+32,32,"ui_%s.bkp",suffixes[i]);
            *(void **)(0x199938+4*i)=locale_def[i];
        }
        ((void (*)(void))target(0x98174))();
        ((void (*)(void))0x85a88)();
        assert(*(void **)0x1b9d14);
#ifdef D35_POWER_FIXTURE
        return verify_global_power();
#endif
        *(int *)0x1b9b28=1;
        if(!strcmp(argv[3],"classic-counter")) {
            check_classic_counter();
            return 0;
        }
        if(!strcmp(argv[3],"volume-review")) {
            void (*hardware)(int)=(void *)target(0x12644);
            hardware(6);
            assert(*(int *)0x1998dc==6);
            const unsigned volume_keys[]={0,DOWN,DOWN,DOWN,LEFT,RIGHT,B};
            capture_base="volume";
            drive(volume_keys,sizeof(volume_keys)/sizeof(*volume_keys));
            file_contents("setting.xml","volume=\"6\"");
            file_contents("setting.xml","brightness=\"3\"");
            file_contents("setting.xml","language=\"1\"");
            const unsigned theme_keys[]={0,DOWN,A,0,B};
            drive(theme_keys,sizeof(theme_keys)/sizeof(*theme_keys));
            file_contents("d35-launcher1/d35-loader.cfg","0CS");
            ((void (*)(void))target(0x98174))(); /* reboot in Classic */
            patch(0x8dfe4,(uintptr_t)classic_dialog);
            stock_options=classic_changing=true;
            const unsigned back[]={8,0,A,0,B};
            drive(back,sizeof(back)/sizeof(*back));
            file_contents("d35-launcher1/d35-loader.cfg","0NS");
            file_contents("setting.xml","volume=\"6\"");
            puts("PASS hardware volume, Settings adjustment, saved Classic boot and return to New");
            return 0;
        }
        if(!strcmp(argv[3],"exit-review")) {
            capture_exit_review();
            return 0;
        }
        if(classic_case) {
            patch(0x8dfe4,(uintptr_t)classic_dialog);
            ((void (*)(void))target(0x984dc))();
            assert(stock_settings_visits==1 && frames==1);
            stock_options=true;
            classic_changing=true;
            const unsigned open[]={8,0,A,0,B};
            drive(open,sizeof(open)/sizeof(*open));
            assert(stock_settings_visits==2 && frames>=2);
            file_contents("d35-launcher1/d35-loader.cfg","0NP");
            puts("PASS Classic loads the original Settings member and START opens the launcher options with a route back to New");
            return 0;
        }
        if(review) {
            const unsigned paint[]={0,DOWN,DOWN,A,0,A,0,A,0,DOWN,DOWN,DOWN,DOWN,A,0,
                                    DOWN,DOWN,B,0,DOWN,DOWN,B};
            drive(paint,sizeof(paint)/sizeof(*paint));
            capture_base="pause";
            frames=0;
            capture_pause_review();
            capture_list_review();
            return 0;
        }
        const unsigned paint[]={0,DOWN,DOWN,DOWN,DOWN,A,0,DOWN,DOWN,DOWN,DOWN,B,0,
                                DOWN,DOWN,DOWN,A,0,B,B};
        drive(paint,sizeof(paint)/sizeof(*paint));
        puts("PASS Settings, music picker and reset draw one icon plus estimate with the stock overlay suppressed");
        return 0;
    }
    route();
    return 0;
}

static void capture_exit_review(void)
{
    capture_base="pause";
    frames=0;
    uint16_t *pause=(uint16_t *)settings;
    char source[1024];
    snprintf(source,sizeof(source),"%s/game.raw",work);
    size_t bytes;
    unsigned char *art=read_data(source,&bytes);
    unsigned offset=*(unsigned *)art;
    assert(bytes>=offset+sizeof(settings));
    memcpy(pause,art+offset,sizeof(settings));
    free(art);
    void (*draw)(uint16_t *,unsigned,unsigned,size_t)=(void *)target(0x9bbec);
    draw(pause,640,480,1280);
    keys=(const unsigned[]){DOWN,DOWN,DOWN,DOWN,DOWN,A};
    key_count=6; key_index=0;
    unsigned (*poll)(void)=(void *)target(0x9bc08);
    for(unsigned i=0;i<5;++i) assert(poll()==0);
    assert(poll()==DOWN);
    capture_base="exit";
    frames=0;
    /* Enter through the stock pause call site so art loading, dimming and
     * cleanup run before and after the modal input and display hooks. */
    patch(0x92450,(uintptr_t)exercise_exit_actions);
    int (*exit_game)(void)=(void *)target(0x9bc2c);
    simulated_exit=1;
    assert(exit_game()==1 && *(unsigned *)0x1b9ce8==0);
    /* Stock redraws the pause UI on cancel before opening Exit again. */
    capture_base="pause";
    draw(pause,640,480,1280);
    capture_base="reopen";
    simulated_exit=0;
    assert(exit_game()==0 && *(unsigned *)0x1b9ce8==1);
    puts("PASS six pause options, held-A guard, three Exit actions, back and reopen");
}

static void capture_pause_review(void)
{
    capture_exit_review();
    capture_base="controls";
    frames=0;
    patch(0x164abc,(uintptr_t)controls_alloc);
    patch(0x164d58,(uintptr_t)controls_free);
    patch(0xa34c0,(uintptr_t)controls_update);
    patch(0x896ac,(uintptr_t)controls_save);
    unsigned *mapping=(unsigned *)0x1bb770;
    const unsigned bindings[]={10,11,9,8,0,1};
    for(unsigned player=0;player<4;++player) memcpy(mapping+player*6,bindings,sizeof(bindings));
    *(unsigned *)0x1b9c74=30;
    keys=(const unsigned[]){0,A,0,LEFT,B,A,0,LEFT,0x1000,A,0,0x300,UP,UP,RIGHT,DOWN,B};
    key_count=17; key_index=0;
    int (*controls_entry)(void)=(void *)0x8f5c0;
    assert(controls_entry()==1 && key_index==key_count && !controls_canvas);
    assert(controls_updates==1 && controls_saves==1 && mapping[2]==0x10008 && mapping[8]==9);
    assert(*(unsigned *)0x1bb7d0==1);
    puts("PASS real Controls entry: cancel, apply, turbo, default save, and player navigation");
    puts("PASS review frames: Settings battery modes, Language picker, pause and Exit");
}
