// SPDX-License-Identifier: GPL-3.0-only
// QEMU-only standalone IDE transport probe. Never link into a physical image.
#include "ata_pio.hpp"
#include "gpt_slice.hpp"
static uint8_t in8(uint16_t p){uint8_t v;asm volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static uint16_t in16(uint16_t p){uint16_t v;asm volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
static void out8(uint16_t p,uint8_t v){asm volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static void out16(uint16_t p,uint16_t v){asm volatile("outw %0,%1"::"a"(v),"Nd"(p));}
extern "C" void probe_main(uint32_t){
    using namespace hbboot;
    uint8_t sector[512],data[512];
    ata::Pio disk({in8,in16,out8,out16});
    auto finish=[](uint8_t c){out8(0xf4,c);for(;;)asm volatile("cli;hlt");};
    // Test disk geometry and sentinel, never a platform disk.
    if(!disk.identify()||disk.capacity()!=32768)finish(1);
    if(!disk.read_absolute(2048,sector))finish(2);
    const char* magic="HBATA-QEMU-ONLY";
    for(unsigned i=0;magic[i];++i)if(sector[i]!=uint8_t(magic[i]))finish(3);
    partition::Slice s{};
    const uint8_t type[16]={0x51,0x9e,0x04,0xb9,0x4e,0xa7,0xb3,0x44,0x9a,0x3c,0x13,0x62,0xa1,0xf9,0x6e,0x40};
    auto read=[](void* ctx,uint32_t lba,uint8_t* out){
        return static_cast<ata::Pio*>(ctx)->read_absolute(lba,out);
    };
    if(!partition::find(read,&disk,disk.capacity(),type,s)||s.first!=2048||s.sectors!=8192)finish(8);
    for(unsigned i=0;i<512;++i)data[i]=uint8_t(i^0x5a);
    if(disk.transfer(s,8191,2,data,sizeof data,true))finish(4);
    if(!disk.transfer(s,8191,1,data,sizeof data,true))finish(5);
    if(!disk.transfer(s,8191,1,sector,sizeof sector,false))finish(6);
    for(unsigned i=0;i<512;++i)if(data[i]!=sector[i])finish(7);
    finish(0x10);
}
