/* Included by the real-font ARM fixture when built with -DD35_POWER_FIXTURE. */
#include <zlib.h>
static uint32_t power_page[1024];
static unsigned (*scan_power)(unsigned,unsigned);
static int picker_mode, shutdown_commands, power_frames;
static bool inside_core, simulate_igs, already_paused;
static uint16_t screenshot[190*142];
static void *core_token=(void *)0x1230;
static char slot_name[512];
static const char *capture_name;

static void press_power(void)
{
    power_page[0x68/4]=8;
    scan_power(0,0);
    scan_power(0,0);
    power_page[0x68/4]=0;
    scan_power(0,0);
}
static unsigned zero_usb(unsigned port) { assert(port==0); return 0; }
static int idle_delay(unsigned usec) { (void)usec; return 0; }
static int power_access(const char *p,int mode) { (void)p;(void)mode;return 0; }
static int power_open(const char *p,int flags) { assert(!strcmp(p,"/dev/mem") && !flags);return 1; }
static void *power_map(void *addr,size_t n,int prot,int flags,int fd,long offset)
{ assert(!addr && n==4096 && prot==1 && flags==1 && fd==1 && (unsigned)offset==0xd0000000);return power_page; }
static int fake_close(int fd) { assert(fd==1);return 0; }
static unsigned raw_joy(void)
{
    assert(key_index<key_count);
    unsigned key=keys[key_index++];
    *(unsigned *)0x1b9b50=key;
    return key;
}
static void sequence_power(const unsigned *events,unsigned count)
{ keys=events;key_count=count;key_index=0;*(unsigned *)0x1b9b50=0; }
static int simulated_shutdown(const char *command)
{
    assert(!inside_core && !strcmp(command,"/bin/sh /usr/retro/d35-launcher1/power-off.sh"));
    ++shutdown_commands;
    return 256; /* remount refused, verify Retry / Cancel without calling poweroff */
}
static size_t core_size(void) { return 8192; }
static bool core_write(void *data,size_t bytes)
{
    assert(inside_core && bytes==core_size());
    for(unsigned i=0;i<bytes;++i) ((uint8_t *)data)[i]=(uint8_t)(i*37);
    return picker_mode!=1;
}
static void *power_symbol(void *handle,const char *name)
{
    if(handle==core_token) {
        if(!strcmp(name,"retro_serialize_size")) return core_size;
        if(!strcmp(name,"retro_serialize")) return core_write;
    }
    return find(handle,name);
}
static void power_display(const void *pixels,unsigned w,unsigned h,size_t pitch)
{
    assert(w==640 && h==480 && pitch==1280);
    /* Direct Game -> Power -> B must never submit the Pause canvas.
     * The picker in this test only exercises the save writer. */
    if(inside_core && !already_paused && !simulate_igs) assert(pixels!=settings);
    if(pixels!=settings) {
        ++power_frames;
        if(capture_name) {
            char file[1024];
            snprintf(file,sizeof(file),"%s/%s-%d.rgb565",work,capture_name,power_frames);
            FILE *f=fopen(file,"wb");
            assert(f && fwrite(pixels,sizeof(settings),1,f)==1 && !fclose(f));
        }
    }
}
static int power_picker(void)
{
    assert(inside_core);
    if(picker_mode==2) return 1;
    int result=((int (*)(const char *))target(simulate_igs?0x9aa70:0x91d9c))(slot_name);
    if(picker_mode==1 || picker_mode==3) { assert(!result); return 1; }
    assert(result==1);
    if(!simulate_igs) assert(!((FILE *(*)(const char *,const char *))target(0x91db4))(slot_name,"ab"));
    return simulate_igs?1:0;
}
static int native_pause(void)
{
    assert(inside_core);
    if(!simulate_igs)
        ((void (*)(void *,unsigned,unsigned,unsigned))target(0x9bbec))(settings,640,480,1280);
    if(already_paused) {
        uint16_t original[640*480];
        memcpy(original,settings,sizeof(settings));
        press_power();
        assert(!((unsigned (*)(void))0x86368)());
        assert(!memcmp(original,settings,sizeof(settings)));
        /* On a second press choose Save from the nested screen. B unwinds
         * that screen before the parent opens its regular picker. */
        press_power();
        assert(!((unsigned (*)(void))0x86368)());
        assert(((unsigned (*)(void))0x86368)()==B);
    }
    unsigned key=((unsigned (*)(void))target(simulate_igs?0x9b72c:0x9bc08))();
    assert(key==(simulate_igs?B:A));
    return 0;
}
static __attribute__((naked)) unsigned game_word(void *hook __attribute__((unused)),unsigned *word __attribute__((unused)))
{ __asm__ volatile("push {r4,r5,r6,lr}\n\tmov r5,r1\n\tblx r0\n\tmov r0,r3\n\tpop {r4,r5,r6,pc}"); }
static __attribute__((naked)) unsigned enter_home(void *hook __attribute__((unused)))
{ __asm__ volatile("push {r4,lr}\n\tblx r0\n\tmov r0,r4\n\tpop {r4,pc}"); }

static void play_power(const unsigned *events,unsigned count,int expected)
{
    sequence_power(events,count);
    unsigned native=0x80;
    press_power();
    assert(game_word((void *)target(0xa43cc),&native)==9 && native==0x80);
    assert(game_word((void *)target(0xa43cc),&native)==0x80);
    inside_core=true;
    assert(((int (*)(void))target(0xa4660))()==expected);
    inside_core=false;
    assert(key_count==key_index && !*(unsigned *)0x1b9b50);
}

static int verify_global_power(void)
{
    const char *raw=getenv("D35_POWER_RAW"), *scan=getenv("D35_POWER_SCAN");
    assert(raw && scan);
    scan_power=(void *)strtoul(scan,NULL,16);
    patch(strtoul(raw,NULL,16),(uintptr_t)raw_joy);
    patch(0x1537c,(uintptr_t)zero_usb);
    patch(0x11f08,(uintptr_t)idle_delay);
    patch(0x164abc,(uintptr_t)malloc); patch(0x164d58,(uintptr_t)free);
    patch(0x11e0c,(uintptr_t)power_access); patch(0x11da0,(uintptr_t)power_open);
    patch(0x11d70,(uintptr_t)power_map); patch(0x11cd4,(uintptr_t)fake_close);
    patch(0x11d4c,(uintptr_t)simulated_shutdown); patch(0x12010,(uintptr_t)power_symbol);
    patch(0x11b54,(uintptr_t)compress); patch(0x91818,(uintptr_t)power_picker);
    patch(0x9a650,(uintptr_t)power_picker); patch(0x9b9f4,(uintptr_t)native_pause);
    *(uintptr_t *)0x1be388=(uintptr_t)power_display;
    /* The startup config hook runs before the first screen or game. */
    patch(0x83c14,(uintptr_t)wait_display);
    ((void (*)(void))target(0x98178))();
    const unsigned home_keys[]={0,8};
    sequence_power(home_keys,2);
    enter_home((void *)target(0x9846c));
    const unsigned cancel[]={0,B,0};
    sequence_power(cancel+1,2);
    press_power();
    uint16_t before=settings[100];
    assert(!((unsigned (*)(void))0x86368)() && key_index==2 && before==settings[100]);
    assert(!shutdown_commands);
    FILE *f;
    char image[512];
    snprintf(image,sizeof(image),"%s/game-frame.rgb565",work);
    f=fopen(image,"rb");
    uint16_t source[224][256];
    assert(f && fread(source,sizeof(source),1,f)==1 && !fclose(f));
    for(unsigned y=0;y<142;++y) for(unsigned x=0;x<190;++x)
        screenshot[y*190+x]=source[y*224/142][x*256/190];
    const unsigned rect[]={348,90,190,142};
    memcpy((void *)0x199eb8,rect,sizeof(rect));
    *(void **)0x1b7f78=screenshot;
    *(void **)0x1bd5dc=core_token;
    snprintf(slot_name,sizeof(slot_name),"%s/power-fixture.sv0",work);
    play_power(cancel,3,0);
    const unsigned save[]={0,RIGHT,A,0};
    const unsigned error[]={0,RIGHT,A,0,B,0};
    f=fopen(slot_name,"wb");assert(f && fputs("old",f)>=0 && !fclose(f));
    for(picker_mode=1;picker_mode<=3;++picker_mode) {
        capture_name=picker_mode==1?"power-core":picker_mode==3?"power-write":NULL;
        power_frames=0;
        rename_fails=picker_mode==3;
        play_power(picker_mode==2?save:error,picker_mode==2?4:6,0);
        assert(power_frames==(picker_mode==2?2:3));
        capture_name=NULL;
        char old[4]={0};f=fopen(slot_name,"rb");
        assert(f && fread(old,1,4,f)==3 && !strcmp(old,"old") && !fclose(f));
    }
    rename_fails=false;
    picker_mode=0;
    capture_name="game-power"; power_frames=0;
    play_power(save,4,1);
    capture_name=NULL;
    const unsigned dismiss[]={B,0};
    sequence_power(dismiss,2);
    assert(!((unsigned (*)(void))0x86368)() && shutdown_commands==1 && key_index==2);
    f=fopen(slot_name,"rb");assert(f);
    uint32_t n; uint8_t packed[200000],state[8192],thumb[153600];
    assert(fread(&n,4,1,f)==1 && n<sizeof(packed) && fread(packed,1,n,f)==n);
    unsigned long size=sizeof(state);
    assert(uncompress(state,&size,packed,n)==Z_OK && size==sizeof(state));
    for(unsigned i=0;i<size;++i) assert(state[i]==(uint8_t)(i*37));
    size=sizeof(thumb);n=fread(packed,1,sizeof(packed),f);
    assert(!fclose(f) && uncompress(thumb,&size,packed,n)==Z_OK && size==sizeof(thumb));
    assert(!memcmp(thumb,screenshot,sizeof(screenshot)));
    const unsigned nested[]={B,0,RIGHT,A,0};
    sequence_power(nested,5);
    inside_core=already_paused=true;
    assert(((int (*)(void))target(0xa4660))()==1 && key_count==key_index);
    inside_core=already_paused=false;
    sequence_power(dismiss,2);
    assert(!((unsigned (*)(void))0x86368)() && shutdown_commands==2);
    simulate_igs=true; *(unsigned *)0x1998e0=8;
    play_power(cancel,3,0);
    play_power(save,4,1);
    sequence_power(dismiss,2);
    assert(!((unsigned (*)(void))0x86368)() && shutdown_commands==3);
    const unsigned plain[]={0,RIGHT,0,RIGHT,A,0};
    play_power(plain,6,1);
    sequence_power(dismiss,2);
    assert(!((unsigned (*)(void))0x86368)() && shutdown_commands==4);
    puts("PASS physical edge latch, library cancel, stock and IGS game pause, save and plain shutdown, picker cancellation, failed serialize and rename preserve existing slot, round-trip state and thumbnail, shutdown after core return");
    return 0;
}
