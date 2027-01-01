// SPDX-License-Identifier: GPL-3.0-only
#include "ata_ro.hpp"
#include "gpt_scan.hpp"
#include "payload.hpp"
#include "internal_physical.hpp"
namespace hbboot::physical {
namespace {
uint8_t in8(uint16_t p){uint8_t v;asm volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
uint16_t in16(uint16_t p){uint16_t v;asm volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
void out8(uint16_t p,uint8_t v){asm volatile("outb %0,%1"::"a"(v),"Nd"(p));}
#ifndef HB_PHYSICAL_CATALOG_QEMU
void out32(uint16_t p,uint32_t v){asm volatile("outl %0,%1"::"a"(v),"Nd"(p));}
uint32_t in32(uint16_t p){uint32_t v;asm volatile("inl %1,%0":"=a"(v):"Nd"(p));return v;}
uint32_t cfg(unsigned r){out32(0xcf8,0x8000f900u|r);return in32(0xcfc);}
#endif
#ifdef HB_PHYSICAL_CATALOG_QEMU
ata_ro::Reader disk __attribute__((section(".data")))({in8,in16,out8},{0x1f0,0x3f6});
#else
ata_ro::Reader disk __attribute__((section(".data")))({in8,in16,out8},{0x2058,0x2066});
#endif
partition::Slice slice __attribute__((section(".data")))={};
payload::Catalog saved __attribute__((section(".data")))={};
adapters::Inspection state __attribute__((section(".data")))={};
bool opened __attribute__((section(".data")))=false;
bool absolute(void*,uint32_t lba,uint8_t* out){
    uint8_t b[512];if(!disk.read(lba,b))return false;
    for(unsigned i=0;i<512;++i)out[i]=b[i];
    return true;
}
bool sector(void*,uint32_t lba,uint8_t (&out)[512]){
    uint32_t a;return slice.translate(lba,1,a)&&disk.read(a,out);
}
}
void open(){
    if(opened)return;
    opened=true;state.media=adapters::Media::rejected;
#ifndef HB_PHYSICAL_CATALOG_QEMU
    uint32_t old=in32(0xcf8),id=cfg(0),cl=cfg(8),cmd=cfg(4),b0=cfg(16),b1=cfg(20),b4=cfg(32);
    out32(0xcf8,old);ata_ro::Channel channel;
    if(!ata_ro::native_primary(id,cl,cmd,b0,b1,channel)||b4!=0x2041u||(in8(0x2040)&1))return;
#endif
    uint16_t words[256];
    if(!disk.identify(words)||disk.capacity()!=312581808u)return;
    const uint8_t type[16]={0x03,0x90,0x56,0x62,0xff,0x23,0x7e,0x48,0x89,0x53,0x1a,0x5d,0xdb,0xb0,0x04,0xee};
    struct Search {const uint8_t* type;uint32_t capacity;unsigned matches;partition::Slice found;};
    Search search{type,disk.capacity(),0,{}};
    auto visit=[](void* ctx,const partition::Entry& entry){
        auto& s=*static_cast<Search*>(ctx);
        if(partition::same(entry.type,s.type,16)){
            ++s.matches;s.found={entry.first,entry.last-entry.first+1,s.capacity};
        }
    };
    if(!partition::scan(absolute,nullptr,disk.capacity(),visit,&search))return;
    if(!search.matches){state.media=adapters::Media::no_catalog;return;}
    if(search.matches!=1||!search.found.valid())return;
    slice=search.found;
    uint8_t raw[512];
    if(!sector(nullptr,0,raw)||!payload::catalog(raw,slice.sectors,saved))return;
    state.media=adapters::Media::catalog;
    for(unsigned i=0;i<4;++i)if(saved.targets[i].present)
        state.targets[i]=i==0?adapters::Result::available:adapters::Result::abi_pending;
}
adapters::Inspection inspection(){return state;}
bool load_g3(uint8_t* k,uint32_t kc,uint8_t* a,uint32_t ac,uint32_t& ks,uint32_t& as){
    if(state.targets[0]!=adapters::Result::available)return false;
    uint8_t raw[512];payload::Catalog current;
    if(sector(nullptr,0,raw)&&payload::catalog(raw,slice.sectors,current)&&payload::equal(saved.digest,current.digest,32)){
        const auto& r=current.targets[0];
        if(r.present&&r.image.bytes>=10&&r.image.bytes<=kc&&r.archive.bytes<=ac&&
           payload::stage(sector,nullptr,r.image,k,kc)&&
           payload::equal(k,reinterpret_cast<const uint8_t*>("\xeb\x08MVATV1G3"),10)&&
           payload::stage(sector,nullptr,r.archive,a,ac)&&payload::candidate(0,r,k,a)){
            ks=r.image.bytes;as=r.archive.bytes;return true;
        }
    }
    state.targets[0]=adapters::Result::invalid;return false;
}
}
