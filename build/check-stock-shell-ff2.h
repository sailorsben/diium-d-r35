/* Run in a private scratch directory. The host driver supplies an uncompressed
 * FCEUmm state only to reach the overworld. Continue starts a new process. */
static void ff2_button(void (*run)(void),unsigned button)
{
    step(run,button,5);
    step(run,~0u,53);
}

static void replay_ff2_slots(void)
{
    /* Use the same retro_run resolver the stock gameplay loop calls. */
    uint32_t bl=*(uint32_t *)0xa42e8;
    assert(bl>>24==0xeb);
    int32_t disp=(int32_t)(bl<<8)>>6;
    void *(*resolve)(void *,const char *)=(void *)(uintptr_t)(0xa42f0+disp);
    void (*run)(void)=resolve(nes_core,"retro_run");
    void *(*memory)(unsigned)=dlsym(nes_core,"retro_get_memory_data");
    size_t (*size)(unsigned)=dlsym(nes_core,"retro_get_memory_size");
    assert(run && memory && size && size(0)==8192 && size(2)>=2048);
    uint8_t *w=memory(0),*ram=memory(2);
    assert(w && ram);
    const char *test=battery_test;
    capture_frame=1;
    step(run,~0u,4);
    if(!strncmp(test,"cold",4)) {
        unsigned slot=test[4]-'0';
        assert(slot<=4 && (!test[5] || !strcmp(test+5,"-title")) && !getenv("D35_FF2_OVERWORLD"));
        step(run,~0u,2632);
        ff2_button(run,RETRO_DEVICE_ID_JOYPAD_A);
        if(!slot) {
            for(unsigned i=0;i<4;++i) assert(ram[0x88+i]==1);
        } else {
            assert(ram[0x87+slot]==0); /* FF2's own validation result */
            if(test[5]) {
                assert(!publications);
                puts("PASS FF2 title slot");
                return;
            }
            const uint8_t *saved=w+slot*768;
            for(unsigned i=1;i<slot;++i) ff2_button(run,RETRO_DEVICE_ID_JOYPAD_DOWN);
            assert(w[0x18f0]==4*(slot-1));
            ff2_button(run,RETRO_DEVICE_ID_JOYPAD_A);
            step(run,~0u,116);
            assert(ram[0x27]==saved[0x10] && ram[0x28]==saved[0x11]);
            assert(!memcmp(w+0x100,saved+0x100,3*64));
        }
        assert(!publications);
        printf("PASS cold FF2 slot %u\n",slot);
        return;
    }

    assert(getenv("D35_FF2_OVERWORLD"));
    FILE *source=fopen(getenv("D35_FF2_OVERWORLD"),"rb");
    static uint8_t state[65536];
    assert(source);
    size_t n=fread(state,1,sizeof(state),source);
    assert(n && feof(source) && !fclose(source));
    bool (*restore)(const void *,size_t)=dlsym(nes_core,"retro_unserialize");
    assert(restore && restore(state,n) && w==memory(0));
    step(run,~0u,40);
    assert(!publications && w[0x5fe]==0x5a && w[0x8fe]!=0x5a);
    uint8_t original[768];
    memcpy(original,w+768,sizeof(original));
    ff2_button(run,RETRO_DEVICE_ID_JOYPAD_START);
    ff2_button(run,RETRO_DEVICE_ID_JOYPAD_UP);
    assert(w[0x18f0]==16);
    ff2_button(run,RETRO_DEVICE_ID_JOYPAD_A);
    assert(w[766]==0x5a && !publications);
    bool cancel=!strcmp(test,"cancel");
    unsigned slot=cancel?1:test[0]-'0';
    assert(slot>=1 && slot<=4);
    for(unsigned i=1;i<slot;++i) ff2_button(run,RETRO_DEVICE_ID_JOYPAD_DOWN);
    ff2_button(run,RETRO_DEVICE_ID_JOYPAD_A);
    if(slot==1) {
        assert(!memcmp(w,original,768) && memcmp(w+768,original,768));
        assert(!publications); /* Unconfirmed preview is itself checksum-valid. */
        ff2_button(run,cancel?RETRO_DEVICE_ID_JOYPAD_B:RETRO_DEVICE_ID_JOYPAD_A);
        if(cancel) {
            assert(!memcmp(w+768,original,768) && !publications);
            puts("PASS canceled FF2 overwrite");
            return;
        }
    }
    assert(!memcmp(w,w+768*slot,768));
    if(test[1]=='!') assert(!publications);
    else {
        assert(publications==1);
        FILE *f=fopen("bank","rb");
        uint8_t bank[3072];
        assert(f && fread(bank,1,sizeof(bank),f)==sizeof(bank) && fgetc(f)==EOF);
        assert(!fclose(f) && !memcmp(bank+(slot-1)*768,w,768));
    }
    printf("PASS cartridge save slot %u, writes %u\n",slot,publications);
}
