/* The pinned FCEUmm core exposes the whole $6000-$7fff work area. FF2's
 * four cartridge slots are only $6300-$6eff. Never restore the live party,
 * the music driver, menu cursors or other scratch space from this file. */
enum { FF2_SLOT=0x300, FF2_SLOTS=4, FF2_BANK=FF2_SLOT*FF2_SLOTS };
struct ff2_battery {
    void (*run)(void);
    uint8_t *ram;
    char path[384];
    uint8_t saved[FF2_BANK], before[FF2_BANK];
    unsigned retry;
    bool dirty;
};

static bool ff2_valid(const uint8_t *slot)
{
    /* Same marker and wrapping byte sum as FF2's title screen. */
    if(slot[FF2_SLOT-2]!=0x5a) return false;
    unsigned sum=0;
    for(unsigned i=0;i<FF2_SLOT;++i) sum+=slot[i];
    return (sum&255)==255;
}

static bool ff2_read_slots(struct ff2_battery *b)
{
    FILE *f=FOPEN(b->path,"rb");
    if(!f) return FN(0x11e0c,int,const char *,int)(b->path,0)!=0;
    bool ok=!FSEEK(f,0,SEEK_END) && FTELL(f)==FF2_BANK && !FSEEK(f,0,SEEK_SET)
        && FREAD(b->saved,1,FF2_BANK,f)==FF2_BANK;
    if(FCLOSE(f) || !ok) return false;
    /* An unreadable or damaged bank must never be replaced with a blank one. */
    for(unsigned i=0;i<FF2_BANK;i+=FF2_SLOT) {
        if(ff2_valid(b->saved+i)) continue;
        for(unsigned j=0;j<FF2_SLOT;++j) if(b->saved[i+j]) return false;
    }
    COPY(b->ram+FF2_SLOT,b->saved,FF2_BANK);
    return true;
}

static void ff2_flush(struct ff2_battery *b)
{
    if(!b->dirty) return;
    if(save_config_bytes(b->path,b->saved,FF2_BANK)) b->dirty=false;
    else {
        PUTS("FF2 cartridge save write failed");
        b->retry=180;
    }
}

static void ff2_run(void)
{
    struct ff2_battery *b=HOME.nes.battery;
    uint8_t *slots=b->ram+FF2_SLOT;
    /* Loading a .svN restores stale WRAM outside retro_run. Only persist
     * changes the cartridge itself makes during a frame. */
    COPY(b->before,slots,FF2_BANK);
    b->run();
    if(b->retry) --b->retry;
    if(CMP(b->before,slots,FF2_BANK)) {
        for(unsigned i=0;i<FF2_BANK;i+=FF2_SLOT) {
            /* Overwrite PREVIEW swaps two valid parties ($B2C3). Only
             * confirmation ($B27A) copies the party into the selected slot,
             * leaving both copies identical. Cancel swaps them back. */
            if(!CMP(b->before+i,slots+i,FF2_SLOT) ||
               CMP(b->ram,slots+i,FF2_SLOT) || !ff2_valid(slots+i)) continue;
            COPY(b->saved+i,slots+i,FF2_SLOT);
            b->dirty=true;
            b->retry=0;
        }
    }
    if(!b->retry) ff2_flush(b);
}

static void *nes_resolve_run(void *core,void *run)
{
    if(!HOME.nes.active || !HOME.nes.ff2 || !core || !run) return run;
    if(HOME.nes.battery) return ff2_run;
    void *(*memory)(unsigned)=SYM(core,"retro_get_memory_data");
    size_t (*size)(unsigned)=SYM(core,"retro_get_memory_size");
    if(!memory || !size || size(RETRO_MEMORY_SAVE_RAM)!=8192) return run;
    uint8_t *ram=memory(RETRO_MEMORY_SAVE_RAM);
    if(!ram) return run;
    struct ff2_battery *b=ALLOC(sizeof(*b));
    if(!b) return run;
    ZERO(b,0,sizeof(*b));
    b->run=run;
    b->ram=ram;
    if(!suffix(b->path,sizeof(b->path),WORK(),LAUNCHER "/ff2-chaos-rush-2.2b-slots.sav")
       || !ff2_read_slots(b)) {
        PUTS("FF2 cartridge save unreadable, preserving existing file");
        FREE(b);
        return run;
    }
    HOME.nes.battery=b;
    return ff2_run;
}

static void ff2_battery_close(void)
{
    struct ff2_battery *b=HOME.nes.battery;
    if(!b) return;
    ff2_flush(b);
    FREE(b);
    HOME.nes.battery=NULL;
}
