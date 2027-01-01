// SPDX-License-Identifier: GPL-3.0-only
extern "C" {
#include "console.h"
}
#include "ata_ro.hpp"
#include "gpt_slice.hpp"
#ifdef HB_ATA_GPT_PROBE
#include "gpt_scan.hpp"
#endif
[[maybe_unused]] static void out32(uint16_t p,uint32_t v){asm volatile("outl %0,%1"::"a"(v),"Nd"(p));}
static uint32_t in32(uint16_t p){uint32_t v;asm volatile("inl %1,%0":"=a"(v):"Nd"(p));return v;}
static uint8_t in8(uint16_t p){uint8_t v;asm volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static uint16_t in16(uint16_t p){uint16_t v;asm volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
static void out8(uint16_t p,uint8_t v){asm volatile("outb %0,%1"::"a"(v),"Nd"(p));}
[[maybe_unused]] static uint32_t cfg(unsigned r){out32(0xcf8,0x8000f900u|r);return in32(0xcfc);}
extern "C" void probe_main(uint32_t address){
    using namespace hbboot;
    atv_boot_info info;uint32_t span;
    if((address&3)||!atv_ram_range(address,ATV_BOOTARGS_MIN)||
       !atv_decode_bootargs(reinterpret_cast<const uint8_t*>(address),ATV_BOOTARGS_MIN,&info)||
       !atv_video_span(&info.video,&span))return;
    atv_console c;
    if(!atv_console_init(&c,&info.video,reinterpret_cast<volatile uint32_t*>(info.video.base),span))return;
    atv_console_clear(&c);
    atv_console_write(&c,"HONEY BADGER COMPUTER - ATA READ-ONLY\n");
    ata_ro::Channel ch{};
#ifdef HB_ATA_RO_QEMU
    ch={0x1f0,0x3f6};
    atv_console_write(&c,"QEMU TEST ONLY\n");
#else
    uint32_t saved=in32(0xcf8);
    uint32_t id=cfg(0),cl=cfg(8),cmd=cfg(4),b0=cfg(16),b1=cfg(20),b4=cfg(32);
    out32(0xcf8,saved);
    if(!ata_ro::native_primary(id,cl,cmd,b0,b1,ch)||b4!=0x2041u){
        atv_console_write(&c,"PCI GATE REJECTED - NO ATA I/O\n");return;
    }
    if(in8(0x2040)&1){atv_console_write(&c,"DMA ACTIVE - NO ATA COMMANDS\n");return;}
    atv_console_write(&c,"PCI GATE PASS - PRIMARY MASTER\n");
#endif
    ata_ro::Reader disk({in8,in16,out8},ch);
    auto failure=[&](){
        atv_console_write(&c,"READ STOP STAGE ");atv_console_uint(&c,disk.stage());
        atv_console_write(&c," STATUS ");atv_console_hex(&c,disk.status());atv_console_putc(&c,'\n');
    };
    uint16_t w[256];
    if(!disk.identify(w)){failure();return;}
    atv_console_write(&c,"MODEL ");
    for(unsigned i=27;i<47;++i){for(unsigned shift=8;;shift=0){
        char x=char(w[i]>>shift);atv_console_putc(&c,x>=32&&x<=126?x:'?');if(!shift)break;
    }}
    atv_console_write(&c,"\nSECTORS ");atv_console_uint(&c,disk.capacity());atv_console_putc(&c,'\n');
    uint8_t b[512];
    const uint32_t lbas[]={0,1,2,disk.capacity()-1};
    uint32_t crcs[4];
    for(unsigned pass=0;pass<2;++pass){
        for(unsigned i=0;i<4;++i){
            if(!disk.read(lbas[i],b)){failure();return;}
            uint32_t crc=~partition::crc_step(0xffffffff,b,512);
            if(pass==0){
                crcs[i]=crc;atv_console_write(&c,"LBA ");atv_console_uint(&c,lbas[i]);
                atv_console_write(&c," CRC ");atv_console_hex(&c,crc);atv_console_putc(&c,'\n');
            }else if(crcs[i]!=crc){atv_console_write(&c,"REPEAT MISMATCH\n");return;}
        }
    }
#ifdef HB_ATA_GPT_PROBE
    atv_console_write(&c,"REPEAT MATCH - CHECKING GPT\n");
    auto read=[](void* ctx,uint32_t lba,uint8_t* out){
        uint8_t tmp[512];if(!static_cast<ata_ro::Reader*>(ctx)->read(lba,tmp))return false;
        for(unsigned i=0;i<512;++i)out[i]=tmp[i];
        return true;
    };
    struct Report {atv_console* c;unsigned count;bool catalog;};
    Report report{&c,0,false};
    auto visit=[](void* ctx,const partition::Entry& e){
        auto& r=*static_cast<Report*>(ctx);++r.count;
        const uint8_t type[]={0x03,0x90,0x56,0x62,0xff,0x23,0x7e,0x48,0x89,0x53,0x1a,0x5d,0xdb,0xb0,0x04,0xee};
        if(partition::same(e.type,type,16))r.catalog=true;
        if(r.count>6)return;
        atv_console_write(r.c,e.name);atv_console_putc(r.c,' ');
        atv_console_uint(r.c,e.first);atv_console_putc(r.c,'-');atv_console_uint(r.c,e.last);atv_console_putc(r.c,'\n');
    };
    if(!partition::scan(read,&disk,disk.capacity(),visit,&report)){
        atv_console_write(&c,"GPT REJECTED - SAFE HALT\n");return;
    }
    atv_console_write(&c,"GPT BOTH COPIES PASS; COUNT ");atv_console_uint(&c,report.count);atv_console_putc(&c,'\n');
    atv_console_write(&c,report.catalog?"HB CATALOG PARTITION PRESENT\n":"NO HB CATALOG - STOCK DISK\n");
#endif
    atv_console_write(&c,"SAFE HALT - NO MEDIA WRITES\nPHOTOGRAPH SCREEN\n");
}
