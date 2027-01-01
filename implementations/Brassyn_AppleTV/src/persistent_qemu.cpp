// SPDX-License-Identifier: GPL-3.0-only
#include "persistent_qemu.hpp"
namespace hbboot::persistent {
namespace {
uint8_t in8(uint16_t p){uint8_t v;asm volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
uint16_t in16(uint16_t p){uint16_t v;asm volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
void out8(uint16_t p,uint8_t v){asm volatile("outb %0,%1"::"a"(v),"Nd"(p));}
void out16(uint16_t p,uint16_t v){asm volatile("outw %0,%1"::"a"(v),"Nd"(p));}
ata::Pio disk __attribute__((section(".data")))({in8,in16,out8,out16});
partition::Slice slice __attribute__((section(".data")))={};
bool ready __attribute__((section(".data")))=false;
bool read(void* ctx,uint32_t lba,uint8_t* data){return static_cast<ata::Pio*>(ctx)->read_absolute(lba,data);}
}
bool setup(){
    if(ready)return true;
    // Full-size fixtures require both the explicit emulator marker and HBFS marker.
    if(!disk.identify())return false;
    const uint32_t capacity=disk.capacity();
    const bool hybrid_fixture=capacity==312581808;
    const bool layout_fixture=capacity==4194304||hybrid_fixture;
    if(!layout_fixture&&capacity!=1064960)return false;
    uint8_t block[512];
    if(hybrid_fixture){
        const uint8_t tag[]="HBANARCHY-QEMU-ATA-V1";
        if(!disk.read_absolute(34,block)||!partition::same(block,tag,sizeof tag))return false;
    }
    const uint8_t type[16]={0x51,0x9e,0x04,0xb9,0x4e,0xa7,0xb3,0x44,0x9a,0x3c,0x13,0x62,0xa1,0xf9,0x6e,0x40};
    if(!partition::find(read,&disk,disk.capacity(),type,slice)||(layout_fixture?(slice.first<1048576u||slice.first%2048u!=0):slice.first!=2048u)||slice.sectors!=1048576)return false;
    if(!disk.transfer(slice,0,1,block,sizeof block,false)||
       !partition::same(block,reinterpret_cast<const uint8_t*>(layout_fixture?"HBANARCHY-QEMU":"HBPERSIST-QEMU"),14))return false;
    if(!disk.transfer(slice,8481,1,block,sizeof block,false)||
       !partition::same(block,reinterpret_cast<const uint8_t*>("SFB4"),4))return false;
    // HBFS data window must fit, before HBFS mount can replay a journal.
    const uint32_t blocks=partition::le32(block+8),data=partition::le32(block+24);
    if(data!=8866||blocks>(slice.sectors-data)/8)return false;
    ready=true;return true;
}
extern "C" unsigned disk_transfer(uint32_t lba,uint32_t count,uint8_t* buf,uint32_t write){
    return ready&&write<=1&&count&&count<=0x7fffff&&
      disk.transfer(slice,lba,count,buf,count*512,write!=0);
}
}
