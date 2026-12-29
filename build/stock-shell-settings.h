/* The launcher owns Settings and its pickers. The factory reset still
 * runs the stock reset handler after confirmation. */
#include "stock-shell-settings-keycaps.h"

#define UI_FRAME VAR(0x199910,uint16_t *)
#define UI_WIDTH VAR(0x199914,unsigned)
#define UI_HEIGHT VAR(0x199918,unsigned)
#define LED_STEP VAR(0x199ee0,int)
#define VOLUME_STEP VAR(0x1998dc,volatile int)
#define STOCK_VOLUME VAR(0x1b9b4c,volatile int)
#define TIMER_HANDLE VAR(0x19958c,int)
#define UI_WORKERS VAR(0x19bc18,volatile unsigned)

enum { ROW_BRIGHTNESS, ROW_THEME, ROW_BATTERY, ROW_VOLUME, ROW_MUSIC,
       ROW_FRAME_SKIP, ROW_LANGUAGE, ROW_RESET, ROW_POWER, ROW_COUNT,
       VISIBLE_ROWS=5, MUSIC_FILES_MAX=64, SETTINGS_TOP=70,
       SETTINGS_BOTTOM=420, ROW_HEIGHT=52, GROUP_HEIGHT=28 };

struct settings_screen {
    uint16_t *frame;
    char (*tracks)[MUSIC_NAME_MAX+1];
    unsigned row, top, track_count;
    int battery;
    bool factory, reset_confirmed;
    unsigned factory_steps;
    const char *message;
    unsigned shown_volume;
    unsigned xml_lock;
};
#define SETTINGS VAR(0x1c4700,struct settings_screen)
_Static_assert(sizeof(struct settings_screen)<=0x100, "settings screen reservation");

static unsigned bounded_level(int value, unsigned max)
{ return value<0?0:(unsigned)value>max?max:(unsigned)value; }

/* SetLEDLevel skips the entire timer ioctl when retro_version is zero and
 * does not check the ioctl result. This board uses the same timer0 PWM. */
static bool apply_brightness(unsigned step)
{
    if(step>3 || VAR(0x19ba20,int)==1) return false;
    if(VAR(0x1b9ca4,int) && TIMER_HANDLE<0) FN(0x14c60,void,void)();
    if(TIMER_HANDLE<0) TIMER_HANDLE=FN(0x11da0,int,const char *,int)("/dev/timer0",2);
    if(TIMER_HANDLE<0) return false;
    unsigned duty=((const unsigned *)0x199578)[step];
    if(!duty || duty>100) return false;
    unsigned request[]={1,10000,0,3,duty,0};
    if(FN(0x11d40,int,int,unsigned,const void *)(TIMER_HANDLE,0x40185400,request)) return false;
    VAR(0x199588,unsigned)=duty;
    return true;
}

ENTRY void launcher_apply_saved_brightness(int step)
{
    if(step>=0 && step<=3) apply_brightness((unsigned)step);
}

static void *read_stock_config(void)
{
    char path[384];
    if(!suffix(path,sizeof(path),WORK(),"/setting.xml")) return NULL;
    FILE *f=FOPEN(path,"rb");
    if(!f) return NULL;
    void *tree=FN(0xb00a0,void *,void *,FILE *,void *)(NULL,f,NULL);
    FCLOSE(f);
    return tree;
}

static bool write_stock_level(const char *name, unsigned value)
{
    char path[384],tmp[400];
    if(!suffix(path,sizeof(path),WORK(),"/setting.xml") ||
       !suffix(tmp,sizeof(tmp),path,".tmp")) return false;
    int (*replace)(const char *,const char *)=SYM(NULL,"rename");
    if(!replace) return false;
    void *tree=read_stock_config();
    if(!tree) return false;
    void *config=FN(0xb13f0,void *,void *,void *,const char *,const char *,const char *,int)(
        tree,tree,"config",NULL,NULL,1);
    char digits[3]={(char)('0'+value),0,0};
    if(value==10) { digits[0]='1'; digits[1]='0'; }
    bool ok=false;
    if(config) {
        FN(0xacde0,void,void *,const char *,const char *)(config,name,digits);
        FILE *f=FOPEN(tmp,"wb");
        if(f) {
            ok=!FN(0xb01bc,int,void *,FILE *,void *)(tree,f,NULL) &&
                !FN(0x11fb0,int,FILE *)(f) && !FN(0x11b18,int,int)(FN(0x11df4,int,FILE *)(f));
            if(FCLOSE(f)) ok=false;
            if(ok) ok=!replace(tmp,path);
        }
    }
    FN(0xb103c,void,void *)(tree);
    return ok;
}

/* The key thread and both Settings screens edit the same stock XML. Read,
 * change one attribute and replace the file as one serialized operation. */
static void lock_stock_settings(void)
{
    while(__atomic_exchange_n(&SETTINGS.xml_lock,1,__ATOMIC_ACQUIRE))
        FN(0x11f08,int,unsigned)(1000);
}

static bool save_stock_level(const char *name,unsigned value)
{
    lock_stock_settings();
    bool saved=write_stock_level(name,value);
    __atomic_store_n(&SETTINGS.xml_lock,0,__ATOMIC_RELEASE);
    return saved;
}

static bool set_volume_level(unsigned level,bool from_keys)
{
    lock_stock_settings();
    bool saved=write_stock_level("volume",level);
    if(saved || from_keys) {
        /* A hardware press already set the mixer before entering this
         * function. Reapply only if a competing UI change overtook it. */
        bool apply=!from_keys || STOCK_VOLUME!=(int)level;
        VOLUME_STEP=STOCK_VOLUME=(int)level;
        if(apply) FN(0x1258c,void,int)((int)level);
    }
    __atomic_store_n(&SETTINGS.xml_lock,0,__ATOMIC_RELEASE);
    return saved;
}

ENTRY void save_hardware_volume(int level)
{ if(level>=0 && level<=9) set_volume_level((unsigned)level,true); }

ENTRY void save_classic_brightness(void)
{ save_stock_level("brightness",bounded_level(LED_STEP,3)); }

ENTRY void save_classic_language(void)
{
    FN(0x83c14,void,void)();
    if(LOCALE<=10) save_stock_level("language",LOCALE);
}

static int settings_label(uint16_t *frame,unsigned x,unsigned y,unsigned size,uint16_t ink,
                          const char *label)
{
    return FN(0x85c94,int,void *,int,int,int,unsigned,const char *)(
        frame,(int)x,(int)y,(int)size,ink,label);
}

static uint16_t settings_accent(void) { return S.classic?0x8f5e:0xfe49; }

static void settings_confirm_sound(void)
{
    const struct sound cue={(void *)settings_confirm_pcm,2,1,1,44100,0,
        (void *)settings_confirm_pcm,(void *)(settings_confirm_pcm+
        sizeof(settings_confirm_pcm)/sizeof(*settings_confirm_pcm)),0};
    menu_audio_lock();
    FN(0x8750c,void,unsigned,const struct sound *)(1,&cue);
    menu_audio_unlock();
}

static const uint8_t settings_row_icon[ROW_COUNT]={
    [ROW_BRIGHTNESS]=SETTINGS_MASK_BRIGHTNESS, [ROW_THEME]=SETTINGS_MASK_THEME,
    [ROW_BATTERY]=SETTINGS_MASK_BATTERY, [ROW_VOLUME]=SETTINGS_MASK_VOLUME,
    [ROW_MUSIC]=SETTINGS_MASK_MUSIC, [ROW_FRAME_SKIP]=SETTINGS_MASK_FRAME_SKIP,
    [ROW_LANGUAGE]=SETTINGS_MASK_LANGUAGE, [ROW_POWER]=SETTINGS_MASK_POWER,
    [ROW_RESET]=SETTINGS_MASK_RESET,
};

static void settings_mask(uint16_t *frame,unsigned x,unsigned y,
                          const uint8_t mask[][SETTINGS_ICON_SIZE/4],bool mirrored,uint16_t color)
{
    for(unsigned j=0;j<SETTINGS_ICON_SIZE;++j) {
        uint16_t *pixel=frame+(y+j)*640+x;
        unsigned row=mirrored && j>=SETTINGS_ICON_SIZE/2?SETTINGS_ICON_SIZE-1-j:j;
        for(unsigned i=0;i<SETTINGS_ICON_SIZE/4;++i) {
            unsigned coverage=mask[row][i];
            if(coverage)
                for(unsigned k=0;k<4;++k)
                    menu_blend_pixel(pixel+4*i+k,color,5*((coverage>>(6-2*k))&3));
        }
    }
}

static void settings_icon(uint16_t *frame,unsigned x,unsigned y,unsigned icon,bool selected)
{
    uint16_t rim, fill, ink;
    if(S.classic) {
        rim=selected?0x5557:0x3b8f;
        fill=selected?0x1a4a:0x11c8;
        ink=selected?0x9f3e:0xb6fc;
    } else {
        rim=selected?0x9326:0x322c;
        fill=selected?0x4189:0x1148;
        ink=selected?0xfe8c:0xb67c;
    }
    settings_mask(frame,x,y,settings_tiles[0],true,rim);
    settings_mask(frame,x,y,settings_tiles[1],true,fill);
    settings_mask(frame,x,y,settings_masks[icon],false,ink);
}

static void settings_reset_text_clip(void)
{
    /* The stock font uses a shared clip rectangle left by the last screen. */
    unsigned *clip=(unsigned *)0x19bac4;
    clip[0]=0; clip[1]=0; clip[2]=640; clip[3]=480;
}

static void screen_header(uint16_t *frame,const char *title,int battery)
{
    settings_reset_text_clip();
    settings_box(frame,0,0,640,480,S.classic?0x09c9:0x08a4);
    uint16_t chrome=S.classic?0x12ab:0x10e6;
    settings_box(frame,0,0,640,56,chrome);
    settings_box(frame,0,55,640,56,0x328b);
    settings_label(frame,24,8,32,0xffff,title);
    home_battery_at(frame,battery,S.classic,false);
    settings_box(frame,0,430,640,480,chrome);
    settings_box(frame,0,430,640,431,0x328b);
}

static void settings_group(uint16_t *frame,unsigned y,const char *label,unsigned gutter)
{
    int end=settings_label(frame,24,y-12,21,S.classic?0xc6fc:0xc69b,label);
    if(end>24 && (unsigned)end+14<582-gutter)
        settings_box(frame,(unsigned)end+14,y+10,582-gutter,y+11,0x328b);
}

static void screen_row(uint16_t *frame,unsigned y,bool selected,bool divider,unsigned icon,const char *name,unsigned gutter)
{
    if(selected) {
        settings_box(frame,24,y+2,598-gutter,y+ROW_HEIGHT-2,settings_accent());
        settings_box(frame,26,y+4,596-gutter,y+ROW_HEIGHT-4,S.classic?0x1a49:0x21ab);
    } else if(divider) {
        settings_box(frame,88,y+ROW_HEIGHT-1,582-gutter,y+ROW_HEIGHT,0x222a);
    }
    settings_icon(frame,36,y+(ROW_HEIGHT-SETTINGS_ICON_SIZE)/2,icon,selected);
    settings_label(frame,88,y+5,26,0xffff,name);
}

static void settings_chevron(uint16_t *frame,unsigned x,unsigned y,bool right,uint16_t tint)
{
    for(unsigned i=0;i<7;++i) {
        unsigned dx=right?i:6-i;
        settings_box(frame,x+dx,y+i,x+dx+2,y+i+2,tint);
        settings_box(frame,x+dx,y+12-i,x+dx+2,y+14-i,tint);
    }
}

static void menu_button(uint16_t *frame,unsigned x,unsigned y,unsigned button)
{
    uint16_t ink=settings_accent();
    if(button==BUTTON_DPAD) {
        settings_box(frame,x+9,y+1,x+17,y+25,ink);
        settings_box(frame,x+1,y+9,x+25,y+17,ink);
        settings_box(frame,x+11,y+11,x+15,y+15,0x1127);
    } else if(button==BUTTON_ADJUST) {
        settings_chevron(frame,x+1,y+6,false,ink);
        settings_chevron(frame,x+16,y+6,true,ink);
    } else {
        unsigned w=button>=BUTTON_START?32:26;
        uint16_t edge=button==BUTTON_A?0x6db4:button==BUTTON_B?0xbccc:0x5baf;
        for(int row=0;row<26;++row) {
            static const uint8_t round[6]={6,4,3,2,1,1};
            int cap=row<13?row:25-row;
            unsigned inset=cap<6?round[cap]:0;
            settings_box(frame,x+inset,y+row,x+w-inset,y+row+1,edge);
            if(cap) settings_box(frame,x+inset+1,y+row,x+w-inset-1,y+row+1,0x1127);
        }
        if(button==BUTTON_A || button==BUTTON_B)
            settings_label(frame,x+8,y-12,18,0xffff,button==BUTTON_A?"A":"B");
        else if(button==BUTTON_START)
            for(unsigned i=0;i<7;++i)
                settings_box(frame,x+12+i,y+6+i,x+13+i,y+20-i,ink);
        else {
            settings_box(frame,x+9,y+8,x+20,y+15,ink);
            settings_box(frame,x+12,y+11,x+23,y+18,ink);
            settings_box(frame,x+13,y+12,x+22,y+17,0x1127);
        }
    }
}

static void settings_keycap(uint16_t *frame,unsigned x,
                            const uint32_t cap[SETTINGS_CAP_SIZE][SETTINGS_CAP_SIZE])
{
    for(unsigned row=0;row<SETTINGS_CAP_SIZE;++row)
        for(unsigned col=0;col<SETTINGS_CAP_SIZE;++col) {
            uint32_t pixel=cap[row][col];
            menu_blend_pixel(frame+(443+row)*640+x+col,(uint16_t)pixel,pixel>>16);
        }
}

static void settings_footer(uint16_t *frame,const char *action,bool adjust,const char *message)
{
    settings_keycap(frame,541,settings_cap_b);
    settings_label(frame,574,433,22,0xffff,"Back");
    if(message) {
        settings_label(frame,24,434,20,settings_accent(),message);
        return;
    }
    settings_keycap(frame,26,settings_cap_dpad);
    settings_label(frame,60,433,22,0xffff,"Move");
    if(adjust) {
        menu_button(frame,166,442,BUTTON_ADJUST);
        settings_label(frame,202,433,22,0xffff,action);
    } else if(action) {
        settings_keycap(frame,168,settings_cap_a);
        settings_label(frame,202,433,22,0xffff,action);
    }
}

static void screen_scroll(uint16_t *frame,unsigned top,unsigned count,unsigned gutter)
{
    if(count<=VISIBLE_ROWS) return;
    unsigned height=SETTINGS_BOTTOM-SETTINGS_TOP, size=height*VISIBLE_ROWS/count;
    unsigned y=SETTINGS_TOP+(height-size)*top/(count-VISIBLE_ROWS);
    settings_box(frame,615-gutter,SETTINGS_TOP,617-gutter,SETTINGS_BOTTOM,0x2a0a);
    settings_box(frame,614-gutter,y,618-gutter,y+size,0x5b91);
}

static void settings_filename(uint16_t *frame,unsigned x,unsigned y,unsigned size,unsigned width,
                              uint16_t color,const char *name);

static const char *music_value(void)
{
    if(MUSIC.unavailable) return "Track unavailable";
    return MUSIC.mode==MUSIC_OFF?"Off":MUSIC.mode==MUSIC_MP3?"Custom MP3":"Start Line";
}

static const char *language_label(unsigned index)
{
    static const struct { char code[3]; const char *label; } languages[]={
        {"br","Brazilian Portuguese"}, {"cn","Simplified Chinese"}, {"de","German"},
        {"en","English"}, {"es","Spanish"}, {"fr","French"}, {"il","Hebrew"},
        {"jp","Japanese"}, {"ko","Korean"}, {"pt","Portuguese"}, {"ru","Russian"},
    };
    if(index>=11) return NULL;
    const char *entry=VAR(0x199938+4*index,const char *);
    if(!entry || CMP(entry+32,"ui_",3)) return NULL;
    for(unsigned i=0;i<sizeof(languages)/sizeof(*languages);++i)
        if(!CMP(entry+35,languages[i].code,2)) return languages[i].label;
    return NULL;
}

static void draw_settings(void)
{
    uint16_t *frame=SETTINGS.frame;
    shutdown_wait()();
    SETTINGS.battery=HOME_BATTERY;
    screen_header(frame,"Settings",SETTINGS.battery);
    const char *const names[]={"Brightness","Theme","Battery display","Volume","Menu music",
        "Frame skip","Language","Restore factory settings","Power off"};
    const char *const battery_styles[]={"Bars","Bars + %","Solid + %"};
    unsigned y=SETTINGS_TOP;
    SETTINGS.shown_volume=hardware_volume();
    unsigned gutter=!S.classic && (SETTINGS.row==ROW_VOLUME || SETTINGS.shown_volume)?56:0;
    for(unsigned i=0;i<VISIBLE_ROWS && SETTINGS.top+i<ROW_COUNT;++i) {
        unsigned row=SETTINGS.top+i;
        bool selected=row==SETTINGS.row;
        if(i==0 || row==ROW_VOLUME || row==ROW_FRAME_SKIP) {
            settings_group(frame,y,row<ROW_VOLUME?"DISPLAY":row<ROW_FRAME_SKIP?"SOUND":"SYSTEM",gutter);
            y+=GROUP_HEIGHT;
        }
        bool divider=row+1!=ROW_VOLUME && row+1!=ROW_FRAME_SKIP;
        screen_row(frame,y,selected,divider,settings_row_icon[row],names[row],gutter);
        uint16_t ink=selected?settings_accent():0xbdf7;
        const char *value=NULL;
        if(row==ROW_BRIGHTNESS || row==ROW_VOLUME) {
            unsigned n=row==ROW_BRIGHTNESS?bounded_level(LED_STEP,3)+1:bounded_level(VOLUME_STEP,9);
            unsigned max=row==ROW_BRIGHTNESS?4:9;
            char level[]={'0'+n,'/','0'+max,0};
            settings_label(frame,531-gutter,y+6,22,ink,level);
            for(unsigned j=0;(row==ROW_BRIGHTNESS || S.classic) && j<max;++j) {
                unsigned x=405-gutter+112*j/max, next=405-gutter+112*(j+1)/max;
                settings_box(frame,x,y+22,next-3,y+30,j<n?ink:0x3aaf);
            }
            if(selected) {
                settings_chevron(frame,(row==ROW_VOLUME && !S.classic?510:383)-gutter,y+19,false,ink);
                settings_chevron(frame,577-gutter,y+19,true,ink);
            }
        } else if(row==ROW_MUSIC) {
            if(MUSIC.mode==MUSIC_MP3 && !MUSIC.unavailable) {
                settings_filename(frame,387-gutter,y+7,23,181,ink,MUSIC.name);
            } else value=music_value();
        }
        else if(row==ROW_THEME) value=S.classic?"Classic":"New";
        else if(row==ROW_BATTERY) value=battery_styles[S.battery_style];
        else if(row==ROW_FRAME_SKIP) value=S.auto_skip?"Auto":"Off";
        else if(row==ROW_LANGUAGE) value=language_label(LOCALE);
        if(value) {
            unsigned *clip=(unsigned *)0x19bac4;
            clip[2]=569-gutter;
            unsigned start=387-gutter;
            if(row==ROW_LANGUAGE) {
                int width=pause_measure(frame,23,value);
                if(width>179 && width<=270) start=566-gutter-width;
            }
            settings_label(frame,start,y+7,23,ink,value);
            clip[2]=640;
        }
        if(row!=ROW_BRIGHTNESS && row!=ROW_VOLUME)
            settings_chevron(frame,577-gutter,y+19,true,selected?ink:0x5bf2);
        y+=ROW_HEIGHT;
    }
    screen_scroll(frame,SETTINGS.top,ROW_COUNT,gutter);
    if(gutter) volume_meter(frame,640,480,bounded_level(VOLUME_STEP,9));
    const char *const actions[]={"Adjust brightness","Switch theme","Switch display","Adjust volume",
        "Choose music","Switch mode","Choose language","Review reset","Power off"};
    settings_footer(frame,actions[SETTINGS.row],SETTINGS.row==ROW_BRIGHTNESS ||
                   SETTINGS.row==ROW_VOLUME,SETTINGS.message);
    HOME.volume_in_canvas=gutter!=0;
    DISP(frame,640,480,1280);
    HOME.volume_in_canvas=false;
}

static unsigned settings_key_poll(unsigned *held)
{
    unsigned key=launcher_menu_key();
    *held&=HOME_PAD;
    return key&*held?0:key;
}

static void settings_idle(void)
{
    if(HOME_BATTERY<0) FN(0x836b4,void,void)();
    FN(0x11f08,int,unsigned)(16000);
}

static void scan_music_files(void)
{
    char path[384];
    if(!suffix(path,sizeof(path),WORK(),MUSIC_DIR)) return;
    DIR *dir=FN(0x11ca4,DIR *,const char *)(path);
    if(!dir) return;
    SETTINGS.tracks=ALLOC(MUSIC_FILES_MAX*sizeof(*SETTINGS.tracks));
    struct dirent *entry;
    while(SETTINGS.tracks && SETTINGS.track_count<MUSIC_FILES_MAX &&
          (entry=FN(0x11b78,struct dirent *,DIR *)(dir))) {
        if((entry->d_type!=DT_REG && entry->d_type!=DT_UNKNOWN) || !music_filename(entry->d_name)) continue;
        unsigned n=0;
        while(n<MUSIC_NAME_MAX && entry->d_name[n]) ++n;
        COPY(SETTINGS.tracks[SETTINGS.track_count++],entry->d_name,n+1);
    }
    FN(0x11bcc,int,DIR *)(dir);
    for(unsigned i=1;i<SETTINGS.track_count;++i) {
        unsigned j=i;
        char name[MUSIC_NAME_MAX+1];
        COPY(name,SETTINGS.tracks[i],sizeof(name));
        while(j && STRCMP(SETTINGS.tracks[j-1],name)>0) {
            COPY(SETTINGS.tracks[j],SETTINGS.tracks[j-1],sizeof(name));
            --j;
        }
        COPY(SETTINGS.tracks[j],name,sizeof(name));
    }
}

static void settings_filename(uint16_t *frame,unsigned x,unsigned y,unsigned size,unsigned width,
                              uint16_t color,const char *name)
{
    /* The stock renderer understands Latin-1 and three-byte UTF-8. Never
     * feed it a partial sequence, even when shortening a long title. */
    char label[132];
    const unsigned char *src=(const unsigned char *)name;
    unsigned i=0, at=0;
    while(i<sizeof(label)-6 && src[at]) {
        unsigned c=src[at++];
        if(c<128) label[i++]=c;
        else if((c==0xc2 || c==0xc3) && (src[at]&0xc0)==0x80) {
            label[i++]=c;
            label[i++]=src[at++];
        } else if((c&0xf0)==0xe0 && (src[at]&0xc0)==0x80 &&
                  (src[at+1]&0xc0)==0x80 && (c!=0xe0 || src[at]>=0xa0) &&
                  (c!=0xed || src[at]<0xa0)) {
            label[i++]=c;
            label[i++]=src[at++];
            label[i++]=src[at++];
        } else {
            label[i++]='?';
            while((src[at]&0xc0)==0x80) ++at;
        }
    }
    label[i]=0;
    /* The stock font reports the right edge. An empty vertical clip measures
     * without writing pixels; only file labels need measurement. */
    unsigned *clip=(unsigned *)0x19bac4;
    clip[1]=480;
    if(name[at] || settings_label(frame,0,y,size,color,label)>(int)width) {
        do {
            if(i) do { --i; } while(i && ((unsigned char)label[i]&0xc0)==0x80);
            label[i]='.'; label[i+1]='.'; label[i+2]='.'; label[i+3]=0;
        } while(i && settings_label(frame,0,y,size,color,label)>(int)width);
    }
    clip[1]=0;
    clip[2]=x+width;
    settings_label(frame,x,y,size,color,label);
    clip[2]=640;
}

static void music_picker(void)
{
    scan_music_files();
    unsigned row=MUSIC.mode==MUSIC_OFF?1:0, top=0;
    for(unsigned i=0;i<SETTINGS.track_count;++i)
        if(MUSIC.mode==MUSIC_MP3 && !STRCMP(SETTINGS.tracks[i],MUSIC.name)) { row=i+2; break; }
    unsigned total=SETTINGS.track_count+2, held=HOME_PAD|0x2000;
    const char *error=NULL;
    for(;;) {
        if(row>=top+VISIBLE_ROWS) top=row+1-VISIBLE_ROWS;
        if(row<top) top=row;
        shutdown_wait()();
        int battery=HOME_BATTERY;
        screen_header(SETTINGS.frame,"Menu music",battery);
        unsigned volume=hardware_volume();
        settings_group(SETTINGS.frame,SETTINGS_TOP,"CHOOSE A TRACK",0);
        for(unsigned i=top;i<total && i<top+VISIBLE_ROWS;++i) {
            unsigned y=SETTINGS_TOP+GROUP_HEIGHT+(i-top)*ROW_HEIGHT;
            screen_row(SETTINGS.frame,y,i==row,true,i==1?SETTINGS_MASK_MUTE:SETTINGS_MASK_MUSIC,
                       i==0?"Start Line":i==1?"Off":"",0);
            bool active=i==0?MUSIC.mode==MUSIC_BUILTIN:i==1?MUSIC.mode==MUSIC_OFF:
                MUSIC.mode==MUSIC_MP3 && !STRCMP(SETTINGS.tracks[i-2],MUSIC.name);
            if(active) settings_label(SETTINGS.frame,494,y+8,20,settings_accent(),"Selected");
            else if(i==0) settings_label(SETTINGS.frame,494,y+8,20,0xbdf7,"Built-in");
            if(i>=2) {
                /* Distinguish even identical truncated or missing glyphs. */
                char number[]={'0'+(i-1)/10,'0'+(i-1)%10,0};
                settings_label(SETTINGS.frame,88,y+8,20,0xbdf7,number);
                settings_filename(SETTINGS.frame,122,y+5,26,active?360:461,
                                  0xffff,SETTINGS.tracks[i-2]);
            }
        }
        screen_scroll(SETTINGS.frame,top,total,0);
        if(!SETTINGS.track_count)
            settings_label(SETTINGS.frame,29,233,19,0xbdf7,"Add MP3s to retro/d35-launcher1/music");
        settings_footer(SETTINGS.frame,row==1?"Turn music off":"Play this track",false,error);
        DISP(SETTINGS.frame,640,480,1280);
        unsigned key;
        do { settings_idle(); key=settings_key_poll(&held); }
        while(!key && battery==HOME_BATTERY && volume==hardware_volume());
        if(!key) continue;
        error=NULL;
        if(key==0x4000) break;
        if(key==0x10 && row) { --row; vesper_transition(1); }
        if(key==0x40 && row+1<total) { ++row; vesper_transition(1); }
        if(key==0x2000) {
            held|=0x2000;
            if(choose_music(row==0?MUSIC_BUILTIN:row==1?MUSIC_OFF:MUSIC_MP3,
                            row>=2?SETTINGS.tracks[row-2]:NULL)) {
                settings_confirm_sound();
                break;
            }
            error="Could not open or save this track";
        }
    }
    if(SETTINGS.tracks) FREE(SETTINGS.tracks);
    SETTINGS.tracks=NULL;
    SETTINGS.track_count=0;
}

static void language_picker(bool reload)
{
    uint8_t choices[11];
    unsigned count=0,row=0,top=0,held=HOME_PAD|0x2000;
    const char *error=NULL;
    for(unsigned i=0;i<11;++i) {
        if(!language_label(i)) continue;
        if(i==LOCALE) row=count;
        choices[count++]=i;
    }
    if(!count) return;
    for(;;) {
        if(row>=top+VISIBLE_ROWS) top=row+1-VISIBLE_ROWS;
        if(row<top) top=row;
        shutdown_wait()();
        int battery=HOME_BATTERY;
        screen_header(SETTINGS.frame,"Language",battery);
        unsigned volume=hardware_volume();
        settings_group(SETTINGS.frame,SETTINGS_TOP,"CHOOSE A LANGUAGE",0);
        for(unsigned i=top;i<count && i<top+VISIBLE_ROWS;++i) {
            unsigned y=SETTINGS_TOP+GROUP_HEIGHT+(i-top)*ROW_HEIGHT;
            screen_row(SETTINGS.frame,y,i==row,true,SETTINGS_MASK_LANGUAGE,language_label(choices[i]),0);
            if(choices[i]==LOCALE)
                settings_label(SETTINGS.frame,494,y+8,20,settings_accent(),"Selected");
        }
        screen_scroll(SETTINGS.frame,top,count,0);
        settings_footer(SETTINGS.frame,"Apply language",false,error);
        DISP(SETTINGS.frame,640,480,1280);
        unsigned key;
        do { settings_idle(); key=settings_key_poll(&held); }
        while(!key && battery==HOME_BATTERY && volume==hardware_volume());
        if(!key) continue;
        if(key==0x4000) return;
        if(key==0x10 && row) { --row; vesper_transition(1); }
        if(key==0x40 && row+1<count) { ++row; vesper_transition(1); }
        if(key==0x2000) {
            held|=0x2000;
            unsigned language=choices[row];
            if(language==LOCALE || save_stock_level("language",language)) {
                settings_confirm_sound();
                if(language!=LOCALE) {
                    LOCALE=language;
                    if(reload) FN(0x83c14,void,void)();
                }
                return;
            }
            error="Could not save language";
        }
    }
}

ENTRY void launcher_language_picker(void)
{
    if(!launcher_settings_available()) return;
    shutdown_wait()();
    uint16_t *old=SETTINGS.frame;
    uint16_t *canvas=FN(0x164abc,void *,size_t)(HOME_BYTES);
    if(!canvas) return;
    SETTINGS.frame=canvas;
    S.power_underlay=canvas;
    bool owned=HOME.own_battery;
    own_menu_battery(true);
    language_picker(false);
    shutdown_wait()();
    SETTINGS.frame=old;
    S.power_underlay=NULL;
    own_menu_battery(owned);
    DISP(UI_FRAME,640,480,1280);
    FN(0x164d58,void,void *)(canvas);
}

static void adjust_level(unsigned row,int direction)
{
    bool brightness=row==ROW_BRIGHTNESS;
    int max=brightness?3:9;
    int current=(int)bounded_level(brightness?LED_STEP:VOLUME_STEP,(unsigned)max);
    int next=current+direction;
    if(next<0 || next>max) return;
    if(brightness && !apply_brightness((unsigned)next)) {
        SETTINGS.message="Backlight control unavailable";
        return;
    }
    bool saved=brightness?save_stock_level("brightness",(unsigned)next):
                          set_volume_level((unsigned)next,false);
    if(!saved) {
        if(brightness) apply_brightness((unsigned)current);
        SETTINGS.message="Could not save settings";
        return;
    }
    if(brightness) LED_STEP=next;
}

static bool launcher_factory_active(void)
{ return SETTINGS.factory; }

/* The stock reset routine clears its own game lists and resets volume and
 * brightness. Navigate to that one action without showing the old menu. */
static unsigned launcher_factory_navigation(unsigned row,unsigned key)
{
    if(SETTINGS.reset_confirmed) return 0x4000;
    if(SETTINGS.factory_steps++>8 || key==0x4000) return 0x4000;
    return row<3?0x40:0x2000;
}

ENTRY unsigned launcher_reset_key(void)
{
    if(!SETTINGS.factory) return launcher_menu_key();
    SETTINGS.reset_confirmed=true;
    return 0x2000;
}

ENTRY void launcher_reset_frame(const void *frame,unsigned width,unsigned height,size_t pitch)
{
    if(!SETTINGS.factory) DISP(frame,width,height,pitch);
}

static bool confirm_factory(void)
{
    shutdown_wait()();
    screen_header(SETTINGS.frame,"Restore factory settings",HOME_BATTERY);
    settings_box(SETTINGS.frame,24,126,616,306,S.classic?0x1a49:0x21ab);
    settings_icon(SETTINGS.frame,41,148,SETTINGS_MASK_RESET,true);
    settings_label(SETTINGS.frame,92,142,27,0xffff,"Reset launcher preferences?");
    settings_label(SETTINGS.frame,92,193,22,0xd69a,"This also clears favorites and recent games.");
    settings_label(SETTINGS.frame,92,228,22,0xd69a,"A confirms. B returns to Settings.");
    settings_keycap(SETTINGS.frame,26,settings_cap_a);
    settings_label(SETTINGS.frame,59,433,22,0xffff,"Restore");
    settings_keycap(SETTINGS.frame,510,settings_cap_b);
    settings_label(SETTINGS.frame,544,433,22,0xffff,"Cancel");
    DISP(SETTINGS.frame,640,480,1280);
    unsigned held=HOME_PAD|0x2000;
    for(;;) {
        settings_idle();
        unsigned key=settings_key_poll(&held);
        if(key==0x4000) return false;
        if(key==0x2000) return true;
    }
}

static bool launcher_settings_available(void)
{
    return UI_WIDTH==640 && UI_HEIGHT==480 && UI_FRAME && shutdown_wait();
}

static bool launcher_settings(bool from_classic)
{
    if(!launcher_settings_available()) return false;
    /* Stock Settings waits for the preview worker to release the canvas. */
    while(UI_WORKERS&8u) FN(0x11f08,int,unsigned)(1000);
    UI_WORKERS=1;
    shutdown_wait()();
    SETTINGS.frame=UI_FRAME;
    S.settings_pixels=UI_FRAME;
    SETTINGS.row=from_classic?ROW_THEME:ROW_BRIGHTNESS;
    SETTINGS.top=0;
    SETTINGS.message=NULL;
    read_music_setting();
    unsigned held=HOME_PAD|(from_classic?8:0), locale=LOCALE;
    own_menu_battery(true);
    launcher_menu_key();
    draw_settings();
    for(;;) {
        settings_idle();
        unsigned key=settings_key_poll(&held);
        if(S.power_frame) {
            if(!(HOME_PAD&0x2000)) S.accept_held=false;
            if(key==0x2000 || key==0x4000) held|=key;
            if(shutdown_input(key)) shutdown_cancel();
            continue;
        }
        if(!key) {
            if(SETTINGS.battery!=HOME_BATTERY || SETTINGS.shown_volume!=hardware_volume()) draw_settings();
            continue;
        }
        if(key!=0x10 && key!=0x40 && key!=0x80 && key!=0x20 &&
           key!=0x2000 && key!=0x4000 && key!=8) continue;
        SETTINGS.message=NULL;
        if(key==0x4000) break;
        if(key==0x10 && SETTINGS.row) { --SETTINGS.row; vesper_transition(1); }
        else if(key==0x40 && SETTINGS.row+1<ROW_COUNT) { ++SETTINGS.row; vesper_transition(1); }
        else if(key==0x80 || key==0x20) {
            if(SETTINGS.row==ROW_BRIGHTNESS || SETTINGS.row==ROW_VOLUME)
                adjust_level(SETTINGS.row,key==0x20?1:-1);
        } else if(key==0x2000 || key==8) {
            held|=key;
            unsigned row=SETTINGS.row;
            if(key==8 || row==ROW_POWER) {
                if(shutdown_available()) { settings_confirm_sound(); shutdown_open(); held|=0x2000; continue; }
                SETTINGS.message="Power off is unavailable";
            } else if(row==ROW_THEME || row==ROW_FRAME_SKIP || row==ROW_BATTERY) {
                change_option(row==ROW_THEME?2:row==ROW_FRAME_SKIP?1:3);
                if(S.save_failed) SETTINGS.message="Could not save settings";
                else settings_confirm_sound();
            } else if(row==ROW_MUSIC) {
                settings_confirm_sound();
                music_picker();
                held=HOME_PAD;
            } else if(row==ROW_LANGUAGE) {
                settings_confirm_sound();
                language_picker(true);
                held=HOME_PAD;
            } else if(row==ROW_RESET && confirm_factory()) {
                SETTINGS.reset_confirmed=false;
                SETTINGS.factory_steps=0;
                SETTINGS.factory=true;
                FN(0x8dfe4,void,void)();
                SETTINGS.factory=false;
                if(SETTINGS.reset_confirmed) {
                    if(save_options(false,false,BATTERY_BARS)) {
                        S.auto_skip=S.classic=false;
                        S.battery_style=BATTERY_BARS;
                    }
                    choose_music(MUSIC_BUILTIN,NULL);
                    launcher_apply_saved_brightness(LED_STEP);
                }
                held=HOME_PAD;
            }
        }
        if(LOCALE!=locale) break;
        if(SETTINGS.row<SETTINGS.top) SETTINGS.top=SETTINGS.row;
        else if(SETTINGS.row>=SETTINGS.top+VISIBLE_ROWS) SETTINGS.top=SETTINGS.row+1-VISIBLE_ROWS;
        draw_settings();
    }
    shutdown_wait()();
    own_menu_battery(false);
    save_dpad_overlaps();
    return true;
}

ENTRY int search_caret(uint16_t *frame,int x,int y,int height,unsigned color,const char *text)
{
    if(UI_WIDTH!=640 || UI_HEIGHT!=480 || x<2 || x>=640 || y<0 || y>=460 || !frame)
        return FN(0x85c94,int,void *,int,int,int,unsigned,const char *)(frame,x,y,height,color,text);
    /* mui_outputxy_t uses y + 29 as the baseline and renders at size - 4.
     * Use the input font size, since the legacy bracket has its own size. */
    unsigned font_size=VAR(0x199d58,const uint8_t);
    unsigned pixels=font_size>4?font_size-4:20;
    unsigned ascent=(pixels*9+5)/10;
    const unsigned anchor_offset=29-2; /* Favor space above the letters. */
    unsigned anchor=(unsigned)y+anchor_offset;
    unsigned top=ascent<anchor_offset?anchor-ascent:(unsigned)y;
    /* The blink loop copies six columns starting at x - 2, clipped to the field height. */
    unsigned field_bottom=VAR(0x19bad0,const unsigned);
    unsigned bottom=anchor+(pixels+3)/4;
    if(bottom>field_bottom) bottom=field_bottom;
    if(bottom>480) bottom=480;
    settings_box(frame,(unsigned)x,top,(unsigned)x+1,bottom,(uint16_t)color);
    return x+1;
}
