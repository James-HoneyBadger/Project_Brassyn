// SPDX-License-Identifier: GPL-3.0-only
// Read-only QEMU internal catalog probe. No physical build dependency.
#include "ata_pio.hpp"
#include "gpt_slice.hpp"
#include "payload.hpp"
namespace {
using namespace hbboot;
uint8_t in8(uint16_t p){uint8_t v;asm volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
uint16_t in16(uint16_t p){uint16_t v;asm volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
void out8(uint16_t p,uint8_t v){asm volatile("outb %0,%1"::"a"(v),"Nd"(p));}
void out16(uint16_t p,uint16_t v){asm volatile("outw %0,%1"::"a"(v),"Nd"(p));}
struct Context {ata::Pio* disk;partition::Slice slice;};
bool absolute(void* ctx,uint32_t lba,uint8_t* out){return static_cast<ata::Pio*>(ctx)->read_absolute(lba,out);}
bool relative(void* ctx,uint32_t lba,uint8_t (&out)[512]){
    auto& c=*static_cast<Context*>(ctx);
    return c.disk->transfer(c.slice,lba,1,out,sizeof out,false);
}
[[noreturn]] void done(uint8_t c){out8(0xf4,c);for(;;)asm volatile("cli;hlt");}
}
extern "C" void probe_main(uint32_t){
    ata::Pio disk({in8,in16,out8,out16});
    // Explicit synthetic disk size, different from the original 160 GB.
    if(!disk.identify()||disk.capacity()!=4194304)done(1);
    uint8_t block[512];
    const uint8_t type[16]={0x03,0x90,0x56,0x62,0xff,0x23,0x7e,0x48,0x89,0x53,0x1a,0x5d,0xdb,0xb0,0x04,0xee};
    Context ctx{&disk,{}};
    if(!partition::find(absolute,&disk,disk.capacity(),type,ctx.slice))done(2);
    payload::Catalog catalog{};
    if(!relative(&ctx,0,block)||!payload::catalog(block,ctx.slice.sectors,catalog))done(3);
    // Synthetic memory layout only; verified separately by QEMU setup.
    auto* image=reinterpret_cast<uint8_t*>(0x04000000);
    auto* archive=reinterpret_cast<uint8_t*>(0x05000000);
    if(!catalog.targets[0].present||catalog.targets[1].present||catalog.targets[2].present)done(11);
    for(unsigned i=0;i<4;i+=3){
        const auto& r=catalog.targets[i];
        if(i==3&&!r.present)continue; // Mellivora-only diagnostic stage
        if(!r.present||!payload::stage(relative,&ctx,r.image,image,16u*1024*1024))done(4+i);
        if(i==0&&!payload::stage(relative,&ctx,r.archive,archive,12u*1024*1024))done(7);
        if(!payload::candidate(i,r,image,i==0?archive:nullptr))done(8+i);
    }
    done(0x10);
}
