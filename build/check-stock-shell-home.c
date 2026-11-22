/* Execute the actual ARM hooks, with the display, joypad and power read mocked. */
#define D35_STOCK_MENU_ENTRY stock_menu_fixture_main
#include "check-stock-shell-menu.c"
#include <setjmp.h>

enum { W=640,H=480,PIXELS=W*H };
static uint16_t *grid_frame;
static unsigned draws, waits, confirms, unmaps, cue_calls, confirm_cues;
static unsigned events[40], count, next_event;
static uint32_t power_regs[4096/4];
static bool power_case;
static jmp_buf powered_off;
static uint16_t *power_asset;
static unsigned power_views, phase_mask, theme, next_view;
static unsigned power_focus_frames;
static bool power_right;
static uint16_t power_background;
static bool esc_pressed;
static bool percent_case, solid_case, battery_sweep;
static bool stock_case;
static const uint16_t *stock_overlay_frame;
static uint16_t submitted[PIXELS];
static bool volume_case;
static uint16_t *volume_chunk;
static uint16_t game_pixels[224][264];

static void capture(const char *name,const uint16_t *frame)
{
    char file[1024];
    assert(snprintf(file,sizeof(file),"%s/%s.rgb565",work,name)<(int)sizeof(file));
    FILE *out=fopen(file,"wb");
    assert(out && fwrite(frame,PIXELS*2,1,out)==1 && !fclose(out));
}

static void check_stock_anchor(void)
{
    char file[1024];
    size_t size;
    snprintf(file,sizeof(file),"%s/vendor-adc.raw",work);
    void *sprite=read_data(file,&size);
    assert(size==6*48*24*2);
    *(void **)0x1b89fc=sprite;
    *(unsigned *)0x1b81c0=W;
    *(int *)0x19ba30=300;
    *(int *)0x19ba20=0;
    *(int *)0x1b9b28=1;
    void (*stock_adc)(uint16_t *,unsigned)=(void *)0x13e30;
    stock_adc(submitted,W);
    unsigned x0=W,y0=H,x1=0,y1=0;
    for(unsigned y=0;y<H;++y) for(unsigned x=0;x<W;++x) if(submitted[y*W+x]) {
        if(x<x0) x0=x;
        if(x>x1) x1=x;
        if(y<y0) y0=y;
        if(y>y1) y1=y;
    }
    assert(x0==570 && x1==617 && y0==2 && y1==25);
    printf("Stock DisplayADC bounding box (%u,%u)-(%u,%u) inclusive\n",x0,y0,x1,y1);
    free(sprite);
}

static void check_battery(const uint16_t *frame,int band,bool with_percentage)
{
    uint16_t ink=band==4?0xfe11:theme?0x8ddd:0x9dba;
    bool numbered=(with_percentage || solid_case) && band<5;
    unsigned top=theme?3:16, tip=theme?617:solid_case?618:619;
    unsigned left=solid_case?(theme?570:568):(theme?591:593);
    unsigned center=(left+tip-2)/2;
    frame+=top*W;
    if(solid_case) {
        uint16_t rim=frame[center];
        assert(frame[11*W+left]==rim && frame[11*W+tip]==rim);
        assert(frame[5*W+tip]==rim && frame[16*W+tip]==rim);
        assert(frame[4*W+tip]!=rim && frame[17*W+tip]!=rim && frame[11*W+tip+1]!=rim);
        if(numbered) assert(frame[2*W+left+4]!=frame[2*W+tip-4]);
    } else {
        assert(frame[10*W+tip]==ink);
    }
    if(numbered) {
        unsigned light=0,blended=0;
        unsigned origin=solid_case?center-18:left-42;
        for(unsigned y=3;y<19;++y)
            for(unsigned px=origin;px<origin+36;++px) {
                unsigned value=frame[y*W+px];
                if(value==0xf7bf) ++light;
                else if((value>>11)>=13 && value>0x6a66) ++blended;
            }
        assert(light>18 && blended>18);
    }
    if(band==4 && !solid_case) assert(frame[8*W+left+3]==ink);
    if(band==5) assert(frame[10*W+center]==0xff8d);
}

static void grid_wait(void) { ++waits; }
static void *grid_find(void *handle,const char *name)
{
    assert(handle==&driver && !strcmp(name,"WaitDisp"));
    return grid_wait;
}
static void *grid_alloc(size_t bytes)
{
    if(volume_case && (grid_frame || bytes==256*224*2)) {
        assert(!volume_chunk && bytes<=PIXELS*2);
        return volume_chunk=malloc(bytes);
    }
    assert(bytes==PIXELS*2 && !grid_frame);
    return grid_frame=malloc(bytes);
}
static void grid_free(void *pointer)
{
    if(volume_case && pointer==volume_chunk) { free(pointer); volume_chunk=NULL; return; }
    assert(pointer==grid_frame && waits>draws);
    free(pointer);
    grid_frame=NULL;
}
static void grid_draw(const void *pixels,unsigned w,unsigned h,size_t pitch)
{
    if(volume_case) {
        assert(w==W && h==H && pitch==W*2 && waits>draws);
        if(draws==0) memcpy(submitted,pixels,sizeof(submitted));
        else if(draws==1) {
            assert(pixels==volume_chunk && !memcmp(submitted,grid_frame,sizeof(submitted)));
            assert(memcmp(submitted,pixels,sizeof(submitted)));
            capture("home-volume",pixels);
        } else assert(pixels==grid_frame && !memcmp(submitted,pixels,sizeof(submitted)));
        ++draws;
        return;
    }
    assert(w==W && h==H && pitch==W*2 && pixels==grid_frame && waits>draws);
    ++draws;
    if(!power_case) check_battery(grid_frame,*(int *)0x1b9b28,percent_case);
    if(draws==1) capture(solid_case?"home-solid":percent_case?"home-percent":"home-icon",grid_frame);
    if(solid_case && battery_sweep) {
        static const char *const captures[]={"solid-90","solid-70","solid-50","solid-30","solid-10","solid-charging"};
        capture(captures[*(int *)0x1b9b28],grid_frame);
    }
    ((void (*)(uint16_t *,unsigned))0x13e30)(grid_frame,W);
    ((void (*)(uint16_t *,unsigned))target(0x13fc0))(grid_frame,W);
    if(!power_case) check_battery(grid_frame,*(int *)0x1b9b28,percent_case);
    if(next_view) {
        enum { X=77,Y=153,PANEL_W=486,PANEL_H=174 };
        const unsigned view=next_view-1;
        const uint16_t *panel=power_asset+(theme*6+view)*PANEL_W*PANEL_H;
        if(view==0 || view==3) {
            const uint16_t focus=0xfeb0;
            assert((grid_frame[(Y+111)*W+X+90]==focus)==!power_right);
            assert((grid_frame[(Y+111)*W+X+280]==focus)==power_right);
            if(power_focus_frames==0) power_background=grid_frame[61*W+99];
            else assert(power_background==grid_frame[61*W+99]);
            ++power_focus_frames;
        }
        for(unsigned y=0;y<PANEL_H;++y)
            for(unsigned x=0;x<PANEL_W;++x)
                if(panel[y*PANEL_W+x] &&
                   !((view==0 || view==3) && y>=111 && y<148 &&
                     x>=(power_right?251u:61u) && x<(power_right?425u:235u)))
                    assert(grid_frame[(Y+y)*W+X+x]==panel[y*PANEL_W+x]);
        static const char *const names[]={"power-confirm","power-working","power-paused",
                                          "power-retry","power-secured","power-failed"};
        capture(view==0 && power_right?"power-confirm-focused":names[view],grid_frame);
        phase_mask|=1u<<view;
        ++power_views;
        next_view=0;
    }
}
static unsigned grid_joy(void)
{
    assert(next_event<count);
    unsigned event=events[next_event++];
    if(volume_case && (event==0x40000 || event==0x80000)) {
        *(unsigned *)0x1b9ce4=event==0x40000?1:2;
        return 0;
    }
    if(event==0x10000) { power_regs[0x68/4]=8; power_right=false; next_view=1; event=0; }
    if(event==0x20000) { power_regs[0x68/4]=0; event=0; }
    if(power_case && (event==0x20 || event==0x80)) {
        power_right=event==0x20;
        next_view=1;
    }
    if(power_case && event==0x2000 && power_right) next_view=2;
    return event;
}
static int grid_gpio(unsigned pin)
{ assert(pin==0x206); return !esc_pressed; }
static void grid_cue(unsigned channel,const struct sound *cue)
{
    assert(channel==1 && cue->data && cue->type==2 && cue->rate==44100 &&
           !cue->loop && (const char *)cue->end>(const char *)cue->begin);
    if((const char *)cue->end-(const char *)cue->begin==3308*4) ++confirm_cues;
    else ++cue_calls;
}
static void stock_submit(const void *frame,unsigned w,unsigned h,size_t pitch)
{
    assert(frame==stock_overlay_frame && w==W && h==H && pitch==W*2);
    memcpy(submitted,frame,sizeof(submitted));
    ++draws;
}
static void game_volume_submit(const void *frame,unsigned w,unsigned h,size_t pitch)
{
    assert(w==256 && h==224);
    if(frame==game_pixels) { assert(pitch==sizeof(game_pixels[0]) && !volume_chunk); return; }
    assert(frame==volume_chunk && pitch==512);
    for(unsigned y=0;y<h;++y) for(unsigned x=0;x<w;++x)
        if(x<582*w/640 || x>=628*w/640 || y<158*h/480 || y>=322*h/480)
            assert(volume_chunk[y*w+x]==game_pixels[y][x]);
    assert(volume_chunk[(270*h/480)*w+605*w/640]==0xfe49);
    for(unsigned y=0;y<H;++y) for(unsigned x=0;x<W;++x)
        submitted[y*W+x]=volume_chunk[(y*h/H)*w+x*w/W];
    capture("game-volume",submitted);
}
static int grid_delay(unsigned us) { assert(us==20000); return 0; }
static int grid_access(const char *path,int mode)
{
    assert(!strcmp(path,"/usr/retro/d35-launcher1/power-off.sh") && mode==4);
    return power_case?0:-1;
}
static int grid_open(const char *path,int flags)
{ assert(!strcmp(path,"/dev/mem") && flags==0); return 123; }
static long grid_map(void *address,size_t length,int protection,int flags,int fd,long offset)
{
    assert(!address && length==4096 && protection==1 && flags==1 && fd==123 &&
           (uint32_t)offset==0xd0000000u);
    return (long)power_regs;
}
static int grid_close(int fd) { assert(fd==123); return 0; }
static int grid_unmap(void *p,size_t bytes)
{ assert(p==power_regs && bytes==4096); ++unmaps; return 0; }
static int grid_command(const char *command)
{
    if(!strcmp(command,"/bin/sh /usr/retro/d35-launcher1/power-off.sh")) {
        ++confirms;
        next_view=5;
        return 0;
    }
    assert(!strcmp(command,"/sbin/poweroff") && confirms==1);
    longjmp(powered_off,1);
}

static __attribute__((naked)) unsigned dispatch(uintptr_t hook __attribute__((unused)))
{
    __asm__ volatile("push {r4,lr}\n\tblx r0\n\tmov r0,r4\n\tpop {r4,pc}");
}
static void sequence(const unsigned *keys,unsigned n)
{
    assert(n<=sizeof(events)/sizeof(*events));
    memcpy(events,keys,n*sizeof(*keys));
    count=n;
    next_event=0;
}

int main(int argc,char **argv)
{
    assert(argc==3 || argc==4 || argc==5);
    theme=argc>=4 && !strcmp(argv[3],"classic");
    percent_case=argc==5 && !strcmp(argv[4],"percent");
    solid_case=argc==5 && !strcmp(argv[4],"solid");
    stock_case=theme;
    volume_case=argc>=4 && !strcmp(argv[3],"volume");
    work=argv[2];
    map_vendor(argv[1]);
    if(argc==4 && !strcmp(argv[3],"stock-anchor")) {
        check_stock_anchor();
        return 0;
    }
    patch(0x11ce0,(uintptr_t)fopen); patch(0x11f20,(uintptr_t)fclose);
    patch(0x11b84,(uintptr_t)fseek); patch(0x11e84,(uintptr_t)ftell);
    patch(0x11ed8,(uintptr_t)malloc); patch(0x11ddc,(uintptr_t)fread);
    patch(0x11b6c,(uintptr_t)free); patch(0x11ecc,(uintptr_t)memcpy);
    patch(0x11fc8,(uintptr_t)memcmp);
    patch(0x80bec,(uintptr_t)path); patch(0x12010,(uintptr_t)grid_find);
    patch(0x86368,(uintptr_t)grid_joy); patch(0x11f08,(uintptr_t)grid_delay);
    patch(0x11e0c,(uintptr_t)grid_access); patch(0x8750c,(uintptr_t)grid_cue);
    patch(0x157c8,(uintptr_t)grid_gpio);
    patch(0x164abc,(uintptr_t)grid_alloc); patch(0x164d58,(uintptr_t)grid_free);
    *(uintptr_t *)0x1be388=(uintptr_t)(stock_case?stock_submit:grid_draw);
    patch(0x11da0,(uintptr_t)grid_open);
    patch(0x11d70,(uintptr_t)grid_map); patch(0x11cd4,(uintptr_t)grid_close);
    patch(0x11efc,(uintptr_t)grid_unmap); patch(0x11d4c,(uintptr_t)grid_command);
    patch(0x81da0,(uintptr_t)load_stock_settings);
    *(void **)0x1b81a8=&driver;
    *(unsigned *)0x1998d8=1;
    *(unsigned *)0x199914=W;
    *(unsigned *)0x199918=H;
    *(int *)0x1b9b28=1;
    ((void (*)(void))target(0x98174))();
    if(volume_case) {
        const unsigned keys[]={0,0x40000,0x80000,8};
        *(int *)0x1998dc=6;
        sequence(keys,4);
        assert(dispatch(target(0x9846c))==5 && draws==3 && !volume_chunk && !grid_frame);
        /* Optional local FF2 frame. The same checks work on a synthetic frame. */
        char source[1024];
        snprintf(source,sizeof(source),"%s/game-frame.rgb565",work);
        FILE *f=fopen(source,"rb");
        if(f) {
            for(unsigned y=0;y<224;++y) assert(fread(game_pixels[y],2,256,f)==256);
            fclose(f);
        }
        *(uintptr_t *)0x1be388=(uintptr_t)game_volume_submit;
        void (*draw)(const void *,unsigned,unsigned,size_t)=(void *)0xa3438;
        *(unsigned *)0x1b9ce4=1;
        draw(game_pixels,256,224,sizeof(game_pixels[0]));
        *(unsigned *)0x1b9ce4=2;
        draw(game_pixels,256,224,sizeof(game_pixels[0]));
        puts("PASS volume buttons wake idle Home and timeout restores every pixel");
        return 0;
    }
    if(stock_case) {
        unsigned (*key)(void)=(void *)target(0x89dc8);
        unsigned sequence_for_stock[]={0x20};
        sequence(sequence_for_stock,1);
        *(unsigned *)0x1998e0=5;
        assert(dispatch(target(0x9846c))==1 && next_event==0 && !draws);
        assert(key()==0x20);
        assert(dispatch(target(0x9846c))==5 && !draws);
        uint16_t *frame=calloc(PIXELS,sizeof(*frame));
        assert(frame);
        frame[26*W+560]=0x1234; /* a stock ROM-counter pixel outside our badge */
        stock_overlay_frame=frame;
        *(void **)0x199910=frame;
        void (*overlay)(uint16_t *,unsigned)=(void *)target(0x13fc0);
        void (*present)(const void *,unsigned,unsigned,size_t)=(void *)0xa6658;
        for(int band=0;band<=5;++band) {
            *(int *)0x1b9b28=band;
            present(frame,W,H,W*2);
            overlay(frame,W);
            assert(*(int *)0x1b9b24==band);
            check_battery(submitted,band,percent_case);
            assert(submitted[26*W+560]==0x1234 && frame[26*W+438]==0);
        }
        assert(draws==6);
        assert(frame[10*W+515]==0 && frame[43*W+580]==0);
        char art_path[1024];
        assert(snprintf(art_path,sizeof(art_path),"%s/type.raw",work)<(int)sizeof(art_path));
        size_t art_bytes;
        unsigned char *art=read_data(art_path,&art_bytes);
        unsigned offset;
        memcpy(&offset,art+3*16,sizeof(offset)); /* Original NES carousel panel. */
        assert(offset+PIXELS*2<=art_bytes);
        memcpy(frame,art+offset,PIXELS*2);
        *(int *)0x1b9b28=1;
        present(frame,W,H,W*2);
        check_battery(submitted,1,percent_case);
        assert(!memcmp(frame,art+offset,PIXELS*2));
        for(unsigned y=0;y<H;++y) for(unsigned x=0;x<W;++x)
            if(x<(percent_case?549u:570u) || x>=618 || y<2 || y>=26)
                assert(submitted[y*W+x]==frame[y*W+x]);
        capture("classic-carousel",submitted);
        free(art);
        free(frame);
        puts("PASS Classic hands off to the stock carousel and uses one icon with an optional estimate");
        return 0;
    }
    char asset_path[4096];
    assert(snprintf(asset_path,sizeof(asset_path),"%s/d35-launcher1/power-dialog.rgb565",work)
           <(int)sizeof(asset_path));
    size_t asset_bytes;
    power_asset=(uint16_t *)read_data(asset_path,&asset_bytes);
    assert(asset_bytes==2*6*486*174*2+4);
    assert(!memcmp((const uint8_t *)power_asset+asset_bytes-4,"D35P",4));

    const unsigned shortcuts[]={8,1,0x1000,0x8000,0x400,0x800};
    const unsigned modes[]={5,3,4,2,0,6};
    for(unsigned i=0;i<6;++i) {
        unsigned keys[]={0,shortcuts[i]};
        sequence(keys,2);
        assert(dispatch(target(0x9846c))==modes[i] && next_event==2 && !grid_frame);
    }
    if(percent_case || solid_case) {
        unsigned keys[]={0,8};
        battery_sweep=true;
        for(int band=0;band<=5;++band) {
            *(int *)0x1b9b28=band;
            sequence(keys,2);
            assert(dispatch(target(0x9846c))==5);
        }
        battery_sweep=false;
        *(int *)0x1b9b28=1;
        draws-=6;
        puts("PASS New Home renders all five battery percentages and the charging indicator");
    }
    const unsigned types[]={3,2,1,7,5,6,4,0,8,9,10,11};
    unsigned (*type_key)(void)=(void *)target(0x89dc8);
    for(unsigned i=0;i<12;++i) {
        unsigned keys[]={0,0x2000};
        *(unsigned *)0x1c4300=i;
        sequence(keys,2);
        assert(dispatch(target(0x9846c))==1 && *(unsigned *)0x199990==types[i]);
        assert(type_key()==0x2000 && next_event==2 && !grid_frame);
    }
    unsigned navigation[]={0,0x40,0x20,0x10,0x80,0x2000};
    *(unsigned *)0x1c4300=0;
    sequence(navigation,6);
    assert(dispatch(target(0x9846c))==1 && *(unsigned *)0x199990==3 && draws==23);
    assert(cue_calls==4 && confirm_cues>=19);
    // Pressing down on the last row keeps the platform selected. The footer
    // is a key legend; the shoulder buttons still dispatch directly above.
    unsigned bottom[]={0,0x40,0x2000};
    *(unsigned *)0x1c4300=8;
    sequence(bottom,3);
    assert(dispatch(target(0x9846c))==1 && *(unsigned *)0x199990==8 && draws==24);
    assert(cue_calls==4);
    unsigned (*menu_key)(void)=(void *)target(0x884ec);
    unsigned chord[]={9,9};
    sequence(chord,2);
    assert(menu_key()==9);
    esc_pressed=true;
    assert(menu_key()==0x4000);
    esc_pressed=false;
    *(unsigned *)0x1998d8=3;
    const unsigned locale_keys[]={0,8};
    sequence(locale_keys,2);
    assert(dispatch(target(0x9846c))==5 && next_event==2);
    *(unsigned *)0x1998d8=1;
    char home_path[1024], backup_path[1024];
    assert(snprintf(home_path,sizeof(home_path),"%s/d35-launcher1/home-grid.rgb565",work)<(int)sizeof(home_path));
    assert(snprintf(backup_path,sizeof(backup_path),"%s/d35-launcher1/home-grid.fixture-backup",work)<(int)sizeof(backup_path));
    assert(!rename(home_path,backup_path));
    sequence(locale_keys,2);
    unsigned result=dispatch(target(0x9846c));
    assert(!rename(backup_path,home_path));
    assert(result==5 && next_event==2);
    puts("PASS missing grid art keeps New usable and reaches launcher Settings");

    power_case=true;
    unsigned cancel[]={0,0x10000,0x20000,0x20,0x80,0x2000,8};
    sequence(cancel,7);
    assert(dispatch(target(0x9846c))==5 && !confirms && unmaps==1 && !grid_frame);
    unsigned esc_cancel[]={0,9,0,9,8};
    esc_pressed=true;
    sequence(esc_cancel,5);
    assert(dispatch(target(0x9846c))==5 && !confirms && unmaps==2 && !grid_frame);
    esc_pressed=false;
    unsigned confirm[]={0,0x10000,0x20000,0x20,0x2000};
    sequence(confirm,5);
    if(!setjmp(powered_off)) {
        dispatch(target(0x9846c));
        abort();
    }
    assert(confirms==1 && next_event==5);
    assert(power_focus_frames==5 && power_views==7 &&
           phase_mask==((1u<<0)|(1u<<1)|(1u<<4)));
    free(grid_frame);
    free(power_asset);
    puts("PASS ARM home dispatch, 12 ordered stock type IDs, six direct shortcuts, tile-only arrows and New with a non-English locale");
    printf("PASS arrow focus, A cancel/confirm and %s RGB565 confirmation, working and secured frames\n",
           theme?"Classic":"New");
    return 0;
}
