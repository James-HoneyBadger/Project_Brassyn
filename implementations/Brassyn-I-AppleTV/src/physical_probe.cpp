// SPDX-License-Identifier: GPL-3.0-only
// Bus-zero PCI configuration readback only. No device register or disk access.
extern "C" {
#include "console.h"
}
static void out32(uint16_t p,uint32_t v){asm volatile("outl %0,%1"::"a"(v),"Nd"(p));}
static uint32_t in32(uint16_t p){uint32_t v;asm volatile("inl %1,%0":"=a"(v):"Nd"(p));return v;}
static uint32_t cfg(uint32_t slot,uint32_t fn,uint32_t reg){
    out32(0xcf8,0x80000000u|(slot<<11)|(fn<<8)|reg); return in32(0xcfc);
}
extern "C" void probe_main(uint32_t address){
    atv_boot_info info; uint32_t span;
    if((address&3u)||!atv_ram_range(address,ATV_BOOTARGS_MIN)||
       !atv_decode_bootargs(reinterpret_cast<const uint8_t*>(address),ATV_BOOTARGS_MIN,&info)||
       !atv_video_span(&info.video,&span))return;
    atv_console c;
    if(!atv_console_init(&c,&info.video,reinterpret_cast<volatile uint32_t*>(info.video.base),span))return;
    atv_console_clear(&c);
    atv_console_write(&c,"HONEY BADGER COMPUTER - PCI STORAGE PROBE\n");
    atv_console_write(&c,"CONFIG READBACK ONLY - NO DISK I/O\n");
    uint32_t saved=in32(0xcf8), count=0;
    for(uint32_t slot=0;slot<32;++slot){
        if((cfg(slot,0,0)&0xffffu)==0xffffu)continue;
        uint32_t n=(cfg(slot,0,12)&0x00800000u)?8:1;
        for(uint32_t fn=0;fn<n;++fn){
            uint32_t id=cfg(slot,fn,0);
            if((id&0xffffu)==0xffffu)continue;
            uint32_t cl=cfg(slot,fn,8);
            if((cl>>24)!=1u)continue;
            ++count;
            atv_console_write(&c,"SLOT ");atv_console_uint(&c,slot);
            atv_console_write(&c," FN ");atv_console_uint(&c,fn);
            atv_console_write(&c," ID ");atv_console_hex(&c,id);atv_console_putc(&c,'\n');
            atv_console_write(&c,"CLASS ");atv_console_hex(&c,cl);
            atv_console_write(&c," CMD ");atv_console_hex(&c,cfg(slot,fn,4)&0xffffu);atv_console_putc(&c,'\n');
            if(((cfg(slot,fn,12)>>16)&0x7fu)==0){
                for(uint32_t i=0;i<6;i+=2){
                    atv_console_write(&c,"BAR");atv_console_uint(&c,i);atv_console_putc(&c,' ');
                    atv_console_hex(&c,cfg(slot,fn,16+4*i));
                    atv_console_write(&c," BAR");atv_console_uint(&c,i+1);atv_console_putc(&c,' ');
                    atv_console_hex(&c,cfg(slot,fn,20+4*i));atv_console_putc(&c,'\n');
                }
            }
        }
    }
    out32(0xcf8,saved);
    atv_console_write(&c,"STORAGE FUNCTIONS ");atv_console_uint(&c,count);
    atv_console_write(&c,"\nSAFE HALT - PHOTOGRAPH SCREEN\n");
}
