// SPDX-License-Identifier: GPL-3.0-only
#include "internal_qemu.hpp"
#include "ata_pio.hpp"
#include "gpt_slice.hpp"
namespace hbboot::internal {
namespace {
uint8_t in8(uint16_t p){uint8_t v;asm volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
uint16_t in16(uint16_t p){uint16_t v;asm volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
void out8(uint16_t p,uint8_t v){asm volatile("outb %0,%1"::"a"(v),"Nd"(p));}
// No ATA data-OUT implementation in this reader.
void out16(uint16_t,uint16_t){}
ata::Pio disk __attribute__((section(".data")))({in8,in16,out8,out16});
partition::Slice slice __attribute__((section(".data")))={};
payload::Catalog saved __attribute__((section(".data")))={};
adapters::Inspection state __attribute__((section(".data")))={};
bool ready __attribute__((section(".data")))=false;
bool absolute(void* ctx,uint32_t lba,uint8_t* out){return static_cast<ata::Pio*>(ctx)->read_absolute(lba,out);}
bool read(void*,uint32_t lba,uint8_t (&out)[512]){return disk.transfer(slice,lba,1,out,sizeof out,false);}
bool blocks(void*,uint32_t lba,unsigned n,uint8_t* out,unsigned cap){return disk.transfer(slice,lba,n,out,cap,false);}
}
void open(){
    if(!disk.identify())return;
    // A realistic-size hybrid fixture requires an explicit emulator marker.
    // Physical Apple TV images are never accepted by this QEMU-only target.
    if(disk.capacity()!=4194304){
        if(disk.capacity()!=312581808)return;
        uint8_t marker[512];const uint8_t tag[]="HBANARCHY-QEMU-ATA-V1";
        if(!disk.read_absolute(34,marker)||!partition::same(marker,tag,sizeof tag))return;
    }
    const uint8_t type[16]={0x03,0x90,0x56,0x62,0xff,0x23,0x7e,0x48,0x89,0x53,0x1a,0x5d,0xdb,0xb0,0x04,0xee};
    if(!partition::find(absolute,&disk,disk.capacity(),type,slice))return;
    uint8_t raw[512];
    if(!read(nullptr,0,raw)||!payload::catalog(raw,slice.sectors,saved))return;
    state.media=adapters::Media::catalog;
    for(unsigned i=0;i<4;++i)if(saved.targets[i].present)state.targets[i]=adapters::Result::available;
    ready=true;
}
bool available(){return ready;}
adapters::Inspection inspection(){return state;}
bool load_g3(uint8_t* kernel,uint32_t kc,uint8_t* archive,uint32_t ac,uint32_t& ks,uint32_t& as){
    if(!ready||state.targets[0]!=adapters::Result::available)return false;
    uint8_t raw[512];payload::Catalog current;
    if(read(nullptr,0,raw)&&payload::catalog(raw,slice.sectors,current)&&
       payload::equal(saved.digest,current.digest,32)){
        const auto& rec=current.targets[0];
        if(rec.present&&rec.image.bytes>=10&&rec.image.bytes<=kc&&rec.archive.bytes<=ac&&
           payload::stage(read,nullptr,rec.image,kernel,kc,blocks)&&
           payload::equal(kernel,reinterpret_cast<const uint8_t*>("\xeb\x08MVATV1G3"),10)&&
           payload::stage(read,nullptr,rec.archive,archive,ac,blocks)&&
           payload::candidate(0,rec,kernel,archive)){
            ks=rec.image.bytes;as=rec.archive.bytes;return true;
        }
    }
    state.targets[0]=adapters::Result::invalid;return false;
}
bool prepare(const atv_boot_info& info,uint32_t args,unsigned target,native::Prepared& out){
    if(!ready||target>3||state.targets[target]!=adapters::Result::available)return false;
    uint8_t raw[512];payload::Catalog current;
    if(read(nullptr,0,raw)&&payload::catalog(raw,slice.sectors,current)&&
       payload::equal(saved.digest,current.digest,32)&&
       native::prepare(info,args,target,current.targets[target],read,nullptr,out,blocks))return true;
    state.targets[target]=adapters::Result::invalid;return false;
}
}
