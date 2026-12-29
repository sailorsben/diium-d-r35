/* Exercise each actual platform text call, including the selected-file refresh. */
#define main stock_audit_main
#include "check-stock-snes-loader.c"
#undef main

static const char *last_label;
static int capture_text(void *frame,int x,int y,int size,unsigned ink,const char *label)
{
    (void)frame; (void)x; (void)y; (void)size; (void)ink;
    last_label=label;
    return 42;
}

int main(int argc,char **argv)
{
    assert(argc==2);
    map_vendor(argv[1]);
    patch(0x85c94,(uintptr_t)capture_text);
    patch(0x11f74,(uintptr_t)strcmp);
    const uintptr_t sites[]={0x89d64,0x8a4cc,0x86150};
    for(unsigned i=0;i<3;++i) {
        uint32_t branch=*(uint32_t *)sites[i];
        assert(branch>>24==0xeb);
        uintptr_t hook=sites[i]+8+((int32_t)(branch<<8)>>6);
        int (*text)(void *,int,int,int,unsigned,const char *)=(void *)hook;
        *(int *)0x199990=-1; /* the selector consumed the pending index */
        char fc[]="FC", sfc[]="SFC";
        assert(text(NULL,0,0,0,0,fc)==42 && !strcmp(last_label,"NES"));
        assert(text(NULL,0,0,0,0,sfc)==42 && !strcmp(last_label,"SNES"));
        assert(!strcmp(fc,"FC") && !strcmp(sfc,"SFC"));
        assert(text(NULL,0,0,0,0,"FC Classic")==42 && !strcmp(last_label,"FC Classic"));
        assert(text(NULL,0,0,0,0,"GBA")==42 && !strcmp(last_label,"GBA"));
    }
    puts("PASS NES and SNES system headers, secondary labels and original storage strings");
}
