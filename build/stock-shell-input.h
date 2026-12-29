/* Player one's Esc contact shares the stock menu chord. Keep the original
 * menu word intact and retain which contacts actually supplied its bits. */
enum { INPUT_PAIR=9, INPUT_ESC=1u<<16, INPUT_USB_SHIFT=17, INPUT_VALID=1u<<31,
       INPUT_EVENTS=256 };
struct input_event {
    unsigned ms, stage, contacts, native, before, after, pad;
};
struct contact_edge { unsigned sequence, ms, contacts; };
enum { DPAD_RECORDS=32, SEEN_MENU=1, SEEN_GAME=2 };
struct dpad_overlap { unsigned start, duration, first, chord, next, seen; };
struct input_monitor {
    unsigned pending_pair, sample;
    bool tracing, saved, record_contacts;
    unsigned count, edge_start, edge_count;
    struct input_event events[INPUT_EVENTS];
    struct contact_edge edges[INPUT_EVENTS];
    unsigned direction, overlap, overlap_ms, menu_chord;
    unsigned active, completed, written;
    bool occupied_log;
    struct dpad_overlap dpad[DPAD_RECORDS];
};
#define INPUT VAR(0x1c5000,struct input_monitor)
_Static_assert(sizeof(struct input_monitor)<=0x3000,"input monitor reservation");
enum input_stage { GAME_INPUT, PAUSE_INPUT, SLOT_INPUT, OPEN_SLOTS, SAVE_CALL, SAVE_OK, SAVE_ERROR, CLOSE_SLOTS };
static unsigned input_ms(void);

/* Only the GPIO thread starts and closes records. The UI and gameplay mark
 * which reader actually polled during an overlap. Slots are never reused. */
static void observe_overlap(unsigned d,unsigned first,unsigned now)
{
    unsigned active=__atomic_load_n(&INPUT.active,__ATOMIC_RELAXED);
    if(active && INPUT.dpad[active-1].chord==d) return;
    unsigned n=__atomic_load_n(&INPUT.completed,__ATOMIC_RELAXED);
    if(active) {
        struct dpad_overlap *e=&INPUT.dpad[active-1];
        if(!now) now=input_ms();
        e->duration=now-e->start;
        e->next=d;
        __atomic_store_n(&INPUT.active,0,__ATOMIC_RELEASE);
        __atomic_store_n(&INPUT.completed,++n,__ATOMIC_RELEASE);
    }
    if(n<DPAD_RECORDS && (d==0x30 || d==0x60 || d==0x90 || d==0xc0)) {
        struct dpad_overlap *e=&INPUT.dpad[n];
        e->start=now?now:input_ms();
        e->chord=d;
        e->first=first;
        __atomic_store_n(&INPUT.active,n+1,__ATOMIC_RELEASE);
    }
}

static void observe_dpad_reader(unsigned reader)
{
    unsigned active=__atomic_load_n(&INPUT.active,__ATOMIC_ACQUIRE);
    if(active) __atomic_fetch_or(&INPUT.dpad[active-1].seen,reader,__ATOMIC_RELAXED);
}

/* Publish only on navigation or orderly power-off. Keep the first boot's
 * evidence on the card and allow that boot to fill its remaining slots. */
static void save_dpad_overlaps(void)
{
    unsigned n=__atomic_load_n(&INPUT.completed,__ATOMIC_ACQUIRE);
    if(INPUT.occupied_log || n==INPUT.written) return;
    const char *path="/usr/retro/d35-launcher1/dpad-overlaps.log";
    if(!INPUT.written && !FN(0x11e0c,int,const char *,int)(path,0)) {
        INPUT.occupied_log=true;
        return;
    }
    char text[128+64*DPAD_RECORDS];
    int (*print)(char *,const char *,...)=FN(0x11f38,int,char *,const char *,...);
    char *end=text+print(text,"ms duration_ms first chord next readers(menu=1,game=2)\n");
    for(unsigned i=0;i<n;++i) {
        const struct dpad_overlap *e=&INPUT.dpad[i];
        end+=print(end,"%u %u %02x %02x %02x %u\n",e->start,e->duration,e->first,e->chord,e->next,
                   __atomic_load_n(&e->seen,__ATOMIC_RELAXED));
    }
    if(save_config_bytes(path,text,(size_t)(end-text))) INPUT.written=n;
}

/* r4 is ReadJoystick's built-in button word at each of the two call sites.
 * The input thread is the only producer. Sample the existing reads, without
 * polling a GPIO twice or configuring a pin. USB port zero joins player one. */
__attribute__((used,noinline)) static int input_escape(unsigned pin,unsigned built_in)
{
    int level=FN(0x157c8,int,unsigned)(pin);
    INPUT.pending_pair=(built_in&INPUT_PAIR) | (level==0?INPUT_ESC:0);
    return level;
}
__attribute__((naked)) ENTRY void input_escape_read(void)
{ __asm__ volatile("mov r1,r4\n\tb input_escape"); }

__attribute__((used,noinline)) static unsigned input_usb(unsigned port,unsigned built_in)
{
    unsigned usb=FN(0x1537c,unsigned,unsigned)(port);
    volatile uint32_t *gpio=__atomic_load_n(&S.power_gpio,__ATOMIC_ACQUIRE);
    if(gpio) {
        bool down=(gpio[0x68/4]&8)!=0;
        if(down && !S.power_down) __atomic_store_n(&S.power_pending,1,__ATOMIC_RELEASE);
        S.power_down=down;
    }
    unsigned contacts=(built_in&~INPUT_PAIR)|INPUT.pending_pair;
    unsigned sample=contacts|((usb&INPUT_PAIR)<<INPUT_USB_SHIFT)|INPUT_VALID;
    unsigned previous=__atomic_load_n(&INPUT.sample,__ATOMIC_RELAXED);
    __atomic_store_n(&INPUT.sample,sample,__ATOMIC_RELEASE);
    if(previous!=sample && __atomic_load_n(&INPUT.record_contacts,__ATOMIC_ACQUIRE)) {
        unsigned n=__atomic_load_n(&INPUT.edge_count,__ATOMIC_RELAXED);
        struct contact_edge *edge=&INPUT.edges[n%INPUT_EVENTS];
        /* Publish the complete sample before making it visible to the reader. */
        __atomic_store_n(&edge->sequence,0,__ATOMIC_SEQ_CST);
        __atomic_store_n(&edge->ms,input_ms(),__ATOMIC_RELAXED);
        __atomic_store_n(&edge->contacts,sample,__ATOMIC_RELAXED);
        __atomic_store_n(&edge->sequence,n+1,__ATOMIC_RELEASE);
        __atomic_store_n(&INPUT.edge_count,n+1,__ATOMIC_RELEASE);
    }
    return usb;
}
/* A second axis brushing a held direction was present for 40 ms in the
 * returned FF2 trace. Standalone presses and clean turns are immediate. */
__attribute__((used,noinline)) static unsigned stabilize_dpad(unsigned buttons,unsigned usb)
{
    unsigned d=buttons&0xf0, first=INPUT.direction;
    unsigned chord=0, now=0;
    if(!(d&(d-1))) {
        INPUT.direction=d;
        INPUT.overlap=0;
    } else if(first && (d&first) && (d&0x50) && (d&0xa0) &&
              !((d^first)&((d^first)-1))) {
        now=input_ms();
        if(INPUT.overlap!=d) {
            INPUT.overlap=d;
            INPUT.overlap_ms=now;
        }
        if(!(usb&0xf0)) chord=(d<<8)|first;
        if(now-INPUT.overlap_ms<60) buttons=(buttons&~0xf0u)|first;
    } else {
        INPUT.direction=INPUT.overlap=0;
    }
    observe_overlap(d,first,now);
    __atomic_store_n(&INPUT.menu_chord,chord,__ATOMIC_RELEASE);
    return buttons;
}
/* At this pinned call r4 belongs to the stock GPIO scan. Capture raw inputs
 * first, then replace only the built-in word before stock merges USB. */
__attribute__((naked)) ENTRY void input_usb_read(void)
{
    __asm__ volatile("push {r0,lr}\n\tmov r1,r4\n\tbl input_usb\n\tstr r0,[sp]\n\t"
                     "mov r1,r0\n\tmov r0,r4\n\tbl stabilize_dpad\n\tmov r4,r0\n\tpop {r0,pc}");
}

/* Menus compare the entire key word before generating a navigation repeat.
 * Keep the first physical axis there until it releases. Gameplay still
 * receives sustained diagonals. USB and the remaining buttons pass through. */
__attribute__((used,noinline)) static unsigned menu_direction_word(unsigned buttons)
{
    observe_dpad_reader(SEEN_MENU);
    unsigned chord=__atomic_load_n(&INPUT.menu_chord,__ATOMIC_ACQUIRE);
    if(!chord) return buttons;
    if(VAR(0x1b81a0,const volatile unsigned))
        chord=((chord>>1)&0x7070)|((chord&0x1010)<<3);
    return (buttons&0xf0)==(chord>>8)?(buttons&~0xf0u)|(chord&0xf0):buttons;
}

__attribute__((naked)) ENTRY void input_menu_direction(void)
{
    /* LR is the stock port-array cursor here. Only port zero uses this
     * instruction. The next three ports use the load at 0x86404. */
    __asm__ volatile("ldr r0,[lr],#4\n\tpush {r1-r4,ip,lr}\n\tbl menu_direction_word\n\t"
                     "pop {r1-r4,ip,lr}\n\tldr pc,1f\n\t1: .word 0x863bc");
}

static unsigned input_ms(void)
{
    struct { int seconds, nanos; } ts;
    register int call __asm__("r7")=263; /* ARM EABI clock_gettime */
    register int result __asm__("r0")=1; /* CLOCK_MONOTONIC */
    register void *address __asm__("r1")=&ts;
    __asm__ volatile("svc 0":"+r"(result):"r"(call),"r"(address):"memory","cc");
    return result?0:(unsigned)ts.seconds*1000u+(unsigned)ts.nanos/1000000u;
}

static void input_note(enum input_stage stage,unsigned sample,unsigned before,unsigned after)
{
    if(!INPUT.tracing) return;
    unsigned native=VAR(0x1b9b50,const volatile unsigned);
    unsigned n=INPUT.count;
    struct input_event *prev=&INPUT.events[(n-1)%INPUT_EVENTS];
    if(n && prev->stage==(unsigned)stage && prev->contacts==sample && prev->native==native &&
       prev->before==before && prev->after==after) return;
    unsigned pad=0;
    if(stage==GAME_INPUT) {
        for(unsigned id=0;id<16;++id)
            if(FN(0xa2f0c,int16_t,unsigned,unsigned,unsigned,unsigned)(0,1,0,id))
                pad|=1u<<id;
    }
    INPUT.events[n%INPUT_EVENTS]=(struct input_event){input_ms(),stage,sample,native,before,after,pad};
    INPUT.count=n+1;
}

static void input_menu_note(enum input_stage stage)
{
    if(INPUT.tracing)
        input_note(stage,__atomic_load_n(&INPUT.sample,__ATOMIC_ACQUIRE),0,0);
}

ENTRY unsigned input_slot_key(void)
{
    unsigned key=FN(0x86368,unsigned,void)();
    refresh_stock_volume();
    input_menu_note(SLOT_INPUT);
    return key;
}

ENTRY int input_save_slot(const char *path)
{
    input_menu_note(SAVE_CALL);
    int result=S.power_action==GAME_POWER_PICKING?power_save_slot(path):stock_save_state(path);
    if(result>0 && INPUT.tracing) INPUT.saved=true;
    input_menu_note(result>0?SAVE_OK:SAVE_ERROR);
    return result;
}

ENTRY void input_game_frame(void)
{
    observe_dpad_reader(SEEN_GAME);
    FN(0xa3654,void,void)(); /* stock turbo and per-player input snapshot */
    unsigned *game=(unsigned *)0x1bd670;
    unsigned before=*game;
    unsigned sample=__atomic_load_n(&INPUT.sample,__ATOMIC_ACQUIRE);
    if(sample&INPUT_VALID) {
        unsigned genuine=(sample | (sample>>INPUT_USB_SHIFT))&INPUT_PAIR;
        *game=before&(~INPUT_PAIR|genuine);
    }
    if(INPUT.tracing) input_note(GAME_INPUT,sample,before,*game);
}

#define INPUT_LOG "/usr/retro/d35-launcher1/ff2-controls.log"
static void input_begin(void)
{
    INPUT.count=0;
    INPUT.saved=false;
    INPUT.tracing=FN(0x11e0c,int,const char *,int)(INPUT_LOG,0)!=0;
    INPUT.edge_start=__atomic_load_n(&INPUT.edge_count,__ATOMIC_ACQUIRE);
    __atomic_store_n(&INPUT.record_contacts,INPUT.tracing,__ATOMIC_RELEASE);
}

static void input_finish(const char *boot)
{
    if(!INPUT.tracing) return;
    INPUT.tracing=false;
    __atomic_store_n(&INPUT.record_contacts,false,__ATOMIC_RELEASE);
    if(!INPUT.saved) return;
    static const char *const phases[]={"game","pause","slot","open-slots","serialize","saved","save-error","close-slots"};
    char *text=ALLOC(256+128*INPUT_EVENTS);
    if(!text) return;
    unsigned first=INPUT.count>INPUT_EVENTS?INPUT.count-INPUT_EVENTS:0;
    int (*print)(char *,const char *,...)=FN(0x11f38,int,char *,const char *,...);
    char *end=text+print(text,"controls=1 boot=%s dropped=%u\nms stage gpio usb_pair native before after retro\n",
                         boot,first);
    for(unsigned i=first;i<INPUT.count;++i) {
        const struct input_event *e=&INPUT.events[i%INPUT_EVENTS];
        end+=print(end,"%u %s %05x %x %08x %08x %08x %04x\n",e->ms,phases[e->stage],
                   e->contacts&0x1ffff,(e->contacts>>INPUT_USB_SHIFT)&INPUT_PAIR,
                   e->native,e->before,e->after,e->pad);
    }
    unsigned limit=__atomic_load_n(&INPUT.edge_count,__ATOMIC_ACQUIRE);
    unsigned available=limit-INPUT.edge_start;
    unsigned lost=available>INPUT_EVENTS?available-INPUT_EVENTS:0;
    end+=print(end,"contact_edges=%u dropped=%u\nms gpio usb_pair\n",available,lost);
    for(unsigned i=INPUT.edge_start+lost;i!=limit;++i) {
        struct contact_edge *e=&INPUT.edges[i%INPUT_EVENTS];
        if(__atomic_load_n(&e->sequence,__ATOMIC_ACQUIRE)!=i+1) continue;
        unsigned ms=__atomic_load_n(&e->ms,__ATOMIC_RELAXED);
        unsigned sample=__atomic_load_n(&e->contacts,__ATOMIC_RELAXED);
        if(__atomic_load_n(&e->sequence,__ATOMIC_SEQ_CST)==i+1)
            end+=print(end,"%u %05x %x\n",ms,sample&0x1ffff,(sample>>INPUT_USB_SHIFT)&INPUT_PAIR);
    }
    save_config_bytes(INPUT_LOG,text,(size_t)(end-text));
    FREE(text);
}
