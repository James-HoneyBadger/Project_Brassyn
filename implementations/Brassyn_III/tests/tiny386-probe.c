// SPDX-License-Identifier: GPL-3.0-or-later
// Independent synthetic reset-to-paging test for upstream Tiny386.
#include "i386.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct probe { unsigned result, dlab; char serial[256]; size_t used; };
static u8 in8(void *ctx, int port) { (void)ctx; return port == 0x3fd ? 0x60 : 0; }
static void out8(void *ctx, int port, u8 value) {
    struct probe *p=ctx;
    if (port==0x3fb) p->dlab=value&0x80;
    if (port==0x3f8 && !p->dlab && p->used+1<sizeof(p->serial)) p->serial[p->used++]=value;
    if (port==0xf4) p->result=value;
}
int main(int argc,char **argv) {
    if (argc!=2) return 2;
    char *ram=calloc(1,128u*1024*1024);
    if (!ram) return 2;
    FILE *f=fopen(argv[1],"rb");
    if (!f) { free(ram); return 2; }
    size_t n=fread(ram+0x7c00,1,512,f); int extra=fgetc(f); fclose(f);
    if(n!=512 || extra!=EOF || (unsigned char)ram[0x7dfe]!=0x55 || (unsigned char)ram[0x7dff]!=0xaa) { free(ram); return 2; }
    // Synthetic reset-vector trampoline, not a BIOS or a disk boot.
    const unsigned char jump[]={0xea,0x00,0x7c,0x00,0x00};
    memcpy(ram+0xffff0,jump,sizeof(jump));
    struct probe p={0}; CPU_CB *cb=NULL;
    CPUI386 *cpu=cpui386_new(6,ram,128u*1024*1024,&cb);
    cpui386_enable_fpu(cpu); cpui386_reset(cpu);
    cb->io=&p; cb->io_read8=in8; cb->io_write8=out8;
    for(unsigned i=0;i<100000 && !p.result;i++) cpui386_step(cpu,32);
    CPUI386_State state; cpui386_get_state(cpu,&state);
    printf("%s\nresult=0x%x CR0=%08x CR3=%08x cycles=%ld\n",p.serial,p.result,state.cr0,state.cr3,cpui386_get_cycle(cpu));
    int ok=p.result==0x10 && (state.cr0&0x80000001u)==0x80000001u && state.cr3==0x9000 && strstr(p.serial,"PM PAGING FXSR SSE PASS");
    cpui386_delete(cpu); free(ram);
    puts(ok?"TINY386_RESET_PAGING_PASS":"TINY386_RESET_PAGING_FAIL"); return ok?0:1;
}
