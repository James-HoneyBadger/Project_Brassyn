// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "partition_io.hpp"
namespace hbboot::ata {
struct Ports {
    uint8_t (*in8)(uint16_t);
    uint16_t (*in16)(uint16_t);
    void (*out8)(uint16_t,uint8_t);
    void (*out16)(uint16_t,uint16_t);
};
// Explicit research transport: primary master, legacy task file, LBA48.
// No probing of alternate slots, resets, DMA, or retry after a failed command.
class Pio {
    Ports p;
    uint32_t capacity_{};
    bool failed_{};
    void delay(){for(unsigned i=0;i<4;++i)p.in8(0x3f6);}
    bool wait(bool drq){
        for(unsigned i=0;i<1000000;++i){
            uint8_t s=p.in8(0x1f7);
            if(s==0xff||!s)return false;
            if(s&0x80)continue;
            if(s&0x21)return false;
            if(drq ? (s&8)!=0 : (s&8)==0 && (s&0x40)!=0)return true;
        }
        return false;
    }
    bool fail(){failed_=true;return false;}
    bool select(uint32_t lba){
        if(!wait(false))return false;
        p.out8(0x1f6,0x40);delay();
        if(!wait(false))return false;
        p.out8(0x1f2,0);p.out8(0x1f3,uint8_t(lba>>24));
        p.out8(0x1f4,0);p.out8(0x1f5,0);
        p.out8(0x1f2,1);p.out8(0x1f3,uint8_t(lba));
        p.out8(0x1f4,uint8_t(lba>>8));p.out8(0x1f5,uint8_t(lba>>16));
        return true;
    }
public:
    constexpr explicit Pio(Ports io):p(io){}
    uint32_t capacity()const{return capacity_;}
    bool identify(){
        if(failed_||capacity_)return false;
        p.out8(0x3f6,2);p.out8(0x1f6,0xa0);delay();
        if(!wait(false))return fail();
        for(uint16_t i=0x1f2;i<=0x1f5;++i)p.out8(i,0);
        p.out8(0x1f7,0xec);delay();
        if(!wait(true)||p.in8(0x1f4)||p.in8(0x1f5))return fail();
        uint16_t w[256];for(auto& v:w)v=p.in16(0x1f0);
        delay();
        if(!wait(false)||!(w[49]&0x200)|| (w[83]&0xc400)!=0x4400 ||
           ((w[106]&0xc000)==0x4000&&(w[106]&0x1000)&&
            (w[117]!=256||w[118]!=0)))return fail();
        capacity_=uint32_t(w[100])|(uint32_t(w[101])<<16);
        if(!capacity_||w[102]||w[103])return fail();
        return true;
    }
    bool read_absolute(uint32_t lba,uint8_t* dst){
        if(failed_||!dst||lba>=capacity_)return false;
        if(!select(lba))return fail();
        p.out8(0x1f7,0x24);delay();
        if(!wait(true))return fail();
        for(unsigned i=0;i<512;i+=2){uint16_t v=p.in16(0x1f0);dst[i]=uint8_t(v);dst[i+1]=uint8_t(v>>8);}
        delay();return wait(false)||fail();
    }
    // Only a caller with a validated slice may issue a write.
    bool transfer(const partition::Slice& s,uint32_t relative,uint32_t count,
                  uint8_t* data,uint32_t bytes,bool write){
        uint32_t lba;
        if(failed_||s.capacity!=capacity_||!data||count>bytes/512||
           !s.translate(relative,count,lba))return false;
        for(uint32_t i=0;i<count;++i,data+=512){
            if(!write){if(!read_absolute(lba+i,data))return false;continue;}
            if(!select(lba+i))return fail();
            p.out8(0x1f7,0x34);delay();
            if(!wait(true))return fail();
            for(unsigned j=0;j<512;j+=2)p.out16(0x1f0,uint16_t(data[j])|(uint16_t(data[j+1])<<8));
            delay();if(!wait(false))return fail();
        }
        if(write){p.out8(0x1f7,0xea);delay();if(!wait(false))return fail();}
        return true;
    }
};
}
