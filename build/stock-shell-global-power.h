#pragma GCC push_options
#pragma GCC optimize ("Os")
/* The scanner only latches a rising edge. Screen changes, core serialization
 * and shutdown all run on the thread that owns the active menu or game. */
static bool take_power(void)
{
    return __atomic_load_n(&S.power_pending,__ATOMIC_ACQUIRE) &&
           __atomic_exchange_n(&S.power_pending,0,__ATOMIC_ACQ_REL);
}

__attribute__((naked,noinline)) static unsigned stock_power_joy(void)
{
    __asm__ volatile("push {r4-r11,lr}\n\tldr pc,1f\n\t1: .word 0x8636c");
}

static unsigned modal_joy(unsigned *held)
{
    unsigned key=stock_power_joy();
    *held&=HOME_PAD;
    if(key&*held) return 0;
    *held|=key;
    return launcher_escape(key)?0x4000:key;
}

static void game_power_panel(uint16_t *frame,unsigned choice,bool error)
{
    const bool classic=S.applied_classic;
    const uint16_t bg=S.power_art?S.power_art[40*POWER_W+20]:classic?0x1167:0x10e6;
    const uint16_t edge=classic?0x5c53:0x42ee;
    const uint16_t button=classic?0x19a8:0x1948;
    settings_reset_text_clip();
    controls_shape(frame,POWER_X,POWER_Y,POWER_W,POWER_H,12,edge,bg);
    if(S.power_art)
        for(unsigned y=7;y<35;++y) COPY(frame+(POWER_Y+y)*640+306,
                                        S.power_art+y*POWER_W+229,28*2);
    pause_center(frame,181,30,0xffff,error?"Could not save state":"Turn off the handheld?");
    const char *detail=choice==2?"Turn off without saving your progress?":
        !error?"Save your place before turning off?":
        S.power_write_error?"Could not write the file. Check the SD card.":
        "This game could not create a save state.";
    pause_center(frame,216,20,0xc69b,detail);
    static const unsigned starts[]={94,218,425}, widths[]={116,199,121};
    const char *const labels[]={error?"Back":"Cancel",error?"Retry save":"Save & Power Off","Power Off"};
    for(unsigned i=0;i<3;++i) {
        int w=pause_measure(frame,22,labels[i]);
        controls_shape(frame,starts[i],262,widths[i],38,8,edge,button);
        pause_label(frame,starts[i]+((int)widths[i]-w)/2,260,22,0xffff,labels[i]);
    }
    dialog_highlight(frame,starts[choice],262,widths[choice],38);
    pause_center(frame,287,17,0xc69b,"Left / Right   Choose       A   Confirm       B   Cancel");
    DISP(frame,640,480,1280);
}

/* Use a separate display-owned frame. On cancellation the caller's original
 * menu, cursor, mapping draft and game preview are still intact. */
static bool power_modal(uint16_t *background,bool game,bool closing)
{
    if(!background || !pause_layout() || S.power_frame) return false;
    uint16_t *frame=FN(0x164abc,void *,size_t)(HOME_BYTES);
    if(!frame) return false;
    unsigned clip[4];
    COPY(clip,(void *)0x19bac4,sizeof(clip));
    pause_wait();
    COPY(frame,background,HOME_BYTES);
    S.power_frame=frame;
    __atomic_store_n(&S.power_present,frame,__ATOMIC_RELEASE);
    shutdown_prepare_art();
    unsigned held=HOME_PAD, choice=0;
    bool error=S.power_action==GAME_POWER_ERROR;
    S.power_action=GAME_POWER_NONE;
    if(game) {
        const uint16_t *thumb=VAR(0x1b7f78,const uint16_t *);
        if(S.power_from_game && HOME_MODE!=8 && thumb && preview_rect())
            scale_thumbnail(frame,640,480,thumb,PAUSE_RECT[2],PAUSE_RECT[3]);
        for(unsigned i=0;i<640u*480;++i) frame[i]=(frame[i]>>1)&0x7bef;
        S.power_dimmed=true;
        game_power_panel(frame,choice,error);
    } else if(closing) shutdown_confirm();
    else shutdown_message(POWER_CONFIRM,"POWER OFF","SAVE DATA WILL BE FLUSHED","");
    for(;;) {
        FN(0x11f08,int,unsigned)(16000);
        unsigned key=modal_joy(&held);
        if(key==0x4000 || take_power()) break;
        if(!game) {
            S.accept_held=false; /* modal_joy already requires a fresh press */
            if(shutdown_input(key)) break;
        } else if(key==0x2000) {
            if(choice) S.power_action=choice==1?GAME_POWER_SAVE:GAME_POWER_EXIT;
            break;
        } else if((key==0x80 && choice) || (key==0x20 && choice<2)) {
            choice+=key==0x80?-1:1;
            pause_wait();
            game_power_panel(frame,choice,error);
        }
    }
    /* Consume the confirmation or cancel before the picker or game sees it. */
    while(HOME_PAD&held) {
        FN(0x11f08,int,unsigned)(16000);
        stock_power_joy();
    }
    pause_wait();
    __atomic_store_n(&S.power_present,NULL,__ATOMIC_RELEASE);
    S.power_frame=NULL;
    shutdown_release_art();
    COPY((void *)0x19bac4,clip,sizeof(clip));
    if(!S.power_from_game && !S.power_action) DISP(background,640,480,1280);
    pause_wait();
    FN(0x164d58,void,void *)(frame);
    return true;
}

ENTRY unsigned power_menu_key(void)
{
    if(S.power_after_game) {
        if(power_modal(S.power_underlay?S.power_underlay:STOCK_UI_FRAME,false,true))
            S.power_after_game=false;
        return 0;
    }
    if(S.power_action==GAME_POWER_SAVE || S.power_action==GAME_POWER_EXIT ||
       S.power_action==GAME_POWER_ERROR || S.power_action==GAME_POWER_REOPEN) return 0x4000;
    if(take_power() && !S.power_frame && !S.power_from_game &&
       !launcher_factory_active()) {
        if(S.power_action==GAME_POWER_PICKING) {
            S.power_action=GAME_POWER_REOPEN;
            return 0x4000;
        }
        power_modal(S.power_underlay?S.power_underlay:STOCK_UI_FRAME,S.power_in_pause,false);
        return 0;
    }
    return stock_power_joy();
}

__attribute__((noinline,used)) static unsigned game_pause_word(unsigned native)
{
    if(!take_power()) return native;
    S.power_from_game=true;
    return 9; /* stock pause predicate only; never reaches the core input word */
}

__attribute__((naked)) ENTRY void power_game_key(void)
{
    __asm__ volatile("push {r0-r2,ip,lr}\n\tsub sp,sp,#4\n\tldr r0,[r5]\n\t"
                     "bl game_pause_word\n\tmov r3,r0\n\tadd sp,sp,#4\n\tpop {r0-r2,ip,pc}");
}

ENTRY int power_pause_menu(void)
{
    S.power_in_pause=true;
#ifdef D35_STARFOX_NATIVE_AUDIO
    int result=stock_pause_audio();
#else
    int result=FN(0x9b9f4,int,void)();
#endif
    S.power_in_pause=S.power_from_game=false;
    if(S.power_action==GAME_POWER_EXIT) {
        S.power_after_game=true; /* serve at next library poll, after native unload/deinit */
        result=1;
    }
    S.power_action=GAME_POWER_NONE;
    return result;
}

/* The stock writer returns success even when fopen or serialization fails.
 * Build its exact two zlib streams, then flush and replace the slot together. */
static int power_save_slot(const char *original)
{
    S.power_action=GAME_POWER_ERROR;
    S.power_write_error=false;
    char private_path[1024];
    const char *path=original;
    if(S.game.core) {
        if(!state_path(private_path,original)) { S.power_write_error=true; return 0; }
        path=private_path;
    }
    if(!STOCK_HANDLE) return 0;
    size_t (*size)(void)=SYM(STOCK_HANDLE,"retro_serialize_size");
    bool (*serialize)(void *,size_t)=SYM(STOCK_HANDLE,"retro_serialize");
    size_t bytes=size?size():0;
    if(!serialize || !bytes || bytes>32u*1024*1024) return 0;
    size_t bound=bytes+bytes/128+64, image_bound=STOCK_THUMB_BYTES+2048;
    uint8_t *source=ALLOC(bytes>STOCK_THUMB_BYTES?bytes:STOCK_THUMB_BYTES);
    uint8_t *out=ALLOC(4+bound+image_bound);
    bool ok=source && out && serialize(source,bytes);
    int (*compress)(void *,size_t *,const void *,size_t)=FN(0x11b54,int,void *,size_t *,const void *,size_t);
    if(ok) ok=compress(out+4,&bound,source,bytes)==0;
    if(ok) {
        *(uint32_t *)out=bound;
        const uint16_t *thumb=VAR(0x1b7f78,const uint16_t *);
        size_t pixels=PAUSE_RECT[2]*PAUSE_RECT[3];
        if(HOME_MODE!=8 && thumb && preview_rect() && pixels<=STOCK_THUMB_BYTES/2) {
            ZERO(source,0,STOCK_THUMB_BYTES);
            COPY(source,thumb,pixels*2);
            ok=compress(out+4+bound,&image_bound,source,STOCK_THUMB_BYTES)==0;
        } else image_bound=0;
        if(ok) {
            ok=save_config_bytes(path,out,4+bound+image_bound);
            S.power_write_error=!ok;
        }
    }
    FREE(out);
    FREE(source);
    if(ok) S.power_action=GAME_POWER_SAVED;
    return ok;
}

ENTRY FILE *power_thumbnail_append(const char *path,const char *mode)
{
    return S.power_action==GAME_POWER_SAVED?NULL:stock_state_fopen(path,mode);
}

static unsigned power_pause_action(void)
{
    bool resume=S.power_from_game;
    if(resume && S.power_action==GAME_POWER_NONE)
        power_modal(STOCK_UI_FRAME,true,false);
    S.power_from_game=false;
    while(S.power_action==GAME_POWER_SAVE) {
        S.power_action=GAME_POWER_PICKING;
        if(HOME_MODE==8) FN(0x9a650,int,void)();
        else FN(0x91818,int,void)();
        if(S.power_action==GAME_POWER_SAVED) S.power_action=GAME_POWER_EXIT;
        else if(S.power_action==GAME_POWER_ERROR || S.power_action==GAME_POWER_REOPEN) {
            S.power_from_game=resume;
            power_modal(STOCK_UI_FRAME,true,false);
            S.power_from_game=false;
        } else S.power_action=GAME_POWER_NONE;
    }
    if(resume || S.power_action==GAME_POWER_EXIT) {
        PAUSE.menu=false;
        return 0x2000; /* native pause frees its preview and returns to Load_Proc2 */
    }
    S.power_action=GAME_POWER_NONE;
    PAUSE.redraw_only=true;
    return 0x40;
}

/* The IGS pause screen has a separate native picker. B releases its worker
 * and returns to the core. The outer pause hook owns the final exit result. */
ENTRY unsigned power_igs_key(void)
{
    unsigned key=power_menu_key();
    if(!S.power_from_game && !S.power_action) return key;
    unsigned action=power_pause_action();
    PAUSE.redraw_only=false;
    return action==0x2000?0x4000:0;
}
#pragma GCC pop_options
