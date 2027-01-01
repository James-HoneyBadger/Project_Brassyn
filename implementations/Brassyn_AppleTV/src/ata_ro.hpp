// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
namespace hbboot::ata_ro {
struct Io { uint8_t (*in8)(uint16_t); uint16_t (*in16)(uint16_t); void (*out8)(uint16_t,uint8_t); };
struct Channel { uint16_t task, control; };
inline bool native_primary(uint32_t id,uint32_t cl,uint32_t cmd,uint32_t b0,uint32_t b1,Channel& c){
    c={};
    if(id!=0x27df8086u||(cl>>16)!=0x0101u||!(cl&0x100u)||!(cmd&1)||
       !(b0&1)||!(b1&1)|| (b0&~0xffffu)||(b1&~0xffffu))return false;
    uint32_t task=b0&~3u,ctl=b1&~3u;
    // Fail closed for any unexpected hardware mapping on this physical build.
    if(task!=0x2058||ctl!=0x2064)return false;
    c={uint16_t(task),uint16_t(ctl+2)};return true;
}
// No data-output callback, write, flush, reset, DMA, or SET FEATURES command.
class Reader {
    Io p; Channel c; uint32_t cap{}; bool failed{};
    uint8_t status_{}; uint8_t stage_{};
    uint16_t port(unsigned n)const{return uint16_t(c.task+n);}
    void delay(){for(unsigned i=0;i<4;++i)p.in8(c.control);}
    bool wait(bool drq){
        for(unsigned i=0;i<1000000;++i){
            status_=p.in8(port(7));
            if(status_==0xff||!status_)return false;
            if(status_&0x80)continue;
            if(status_&0x21)return false;
            if(drq?(status_&8)!=0:((status_&8)==0&&(status_&0x40)!=0))return true;
        }return false;
    }
    bool fail(){failed=true;return false;}
public:
    constexpr Reader(Io io,Channel channel):p(io),c(channel){}
    uint32_t capacity()const{return cap;}
    uint8_t status()const{return status_;}
    uint8_t stage()const{return stage_;}
    bool identify(uint16_t (&w)[256]){
        if(failed||cap||!c.task||!c.control)return false;
        stage_=1;
        // A deselected/absent previous device can return zero. Do not select
        // over an active command, or a floating (0xff) bus.
        bool idle=false;
        for(unsigned i=0;i<1000000;++i){
            status_=p.in8(port(7));
            if(status_==0xff)return fail();
            if(!(status_&0x88)){idle=true;break;}
        }
        if(!idle)return fail();
        p.out8(c.control,2); // nIEN only, no reset.
        p.out8(port(6),0xa0);delay();
        if(!wait(false))return fail();
        stage_=2;
        for(unsigned i=2;i<=5;++i)p.out8(port(i),0);
        p.out8(port(7),0xec);delay();
        if(!wait(true)||p.in8(port(4))||p.in8(port(5)))return fail();
        for(auto& v:w)v=p.in16(port(0));
        delay();stage_=3;
        if(!wait(false)||!(w[49]&0x200)||(w[83]&0xc400)!=0x4400||
           ((w[106]&0xc000)==0x4000&&(w[106]&0x1000)&&(w[117]!=256||w[118])))return fail();
        cap=uint32_t(w[100])|(uint32_t(w[101])<<16);
        if(!cap||w[102]||w[103]){cap=0;return fail();}
        return true;
    }
    bool read(uint32_t lba,uint8_t (&dst)[512]){
        if(failed||!cap||lba>=cap)return false;
        stage_=4;
        if(!wait(false))return fail();
        p.out8(port(6),0x40);delay();
        if(!wait(false))return fail();
        p.out8(port(2),0);p.out8(port(3),uint8_t(lba>>24));p.out8(port(4),0);p.out8(port(5),0);
        p.out8(port(2),1);p.out8(port(3),uint8_t(lba));p.out8(port(4),uint8_t(lba>>8));p.out8(port(5),uint8_t(lba>>16));
        p.out8(port(7),0x24);delay();stage_=5;
        if(!wait(true))return fail();
        for(unsigned i=0;i<512;i+=2){uint16_t v=p.in16(port(0));dst[i]=uint8_t(v);dst[i+1]=uint8_t(v>>8);}
        delay();stage_=6;return wait(false)||fail();
    }
};
}
