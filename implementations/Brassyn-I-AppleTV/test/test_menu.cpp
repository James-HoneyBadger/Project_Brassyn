// SPDX-License-Identifier: GPL-3.0-only
#include "menu.hpp"
#include "input.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hbboot;
using namespace hbboot::input;
constexpr uint32_t pad=0xaabbccdd;
static atv_boot_info boot(unsigned w,unsigned h) {
    atv_boot_info b{};
    b.video={0x10000000,2,(w+32)*4,w,h,32};
    b.map_addr=0x0f002000; b.map_bytes=192; b.map_stride=48; b.map_version=1;
    return b;
}
static std::vector<uint32_t> frame(State s,unsigned w,unsigned h,const InputStatus* status=nullptr) {
    auto b=boot(w,h);
    std::vector<uint32_t> pixels((w+32)*h,pad);
    assert(render(s,b,pixels.data(),pixels.size()*4,status));
    for(unsigned y=0;y<h;++y)
        for(unsigned x=w;x<w+32;++x) assert(pixels[y*(w+32)+x]==pad);
    return pixels;
}
int main(int argc,char** argv) {
    if(argc==5) {
        unsigned h=!strcmp(argv[1],"720")?720:480, w=h==720?1280:640;
        State s;
        if(!strcmp(argv[3],"mellivora-details")) { s.selected=0;s.page=Page::details; }
        else if(!strcmp(argv[3],"brassyn-details")) { s.selected=3;s.page=Page::details; }
        else if(!strcmp(argv[3],"brassyn")) s.selected=3;
        else if(!strcmp(argv[3],"diagnostics")) { s.selected=3;s.page=Page::diagnostics; }
        else if(strcmp(argv[3],"menu")) return 2;
        InputStatus status{};
        const InputStatus* p=nullptr;
        if(!strcmp(argv[2],"dual")) { status={2,1,0,0,true,0,0,{}};p=&status; }
        else if(!strcmp(argv[2],"usb")) { status={1,1,0,0,true,0,0,{}};p=&status; }
        else if(!strncmp(argv[2],"handoff-",8)||!strncmp(argv[2],"internal-",9)) {
            using adapters::Result;using adapters::Media;
            status={1,1,0,0,true,0,1,{},true};
            status.storage.media=Media::catalog;
            status.internal_catalog=!strncmp(argv[2],"internal-",9);
            unsigned target=s.selected;
            if(target<4)status.storage.targets[target]=(!strcmp(argv[2],"handoff-failed")||!strcmp(argv[2],"internal-failed"))?Result::invalid:
                !strcmp(argv[2],"handoff-verified")?Result::verified_abi_pending:Result::available;
            p=&status;
        }
        else if(!strncmp(argv[2],"storage-",8)) {
            using adapters::Result;using adapters::Media;
            status={1,1,0,0,true,0,1,{}};
            if(!strcmp(argv[2],"storage-valid")) {
                status.storage.media=Media::catalog;
                status.storage.targets[0]=status.storage.targets[1]=Result::headers_ok;
                status.storage.targets[2]=status.storage.targets[3]=Result::abi_pending;
            } else if(!strcmp(argv[2],"storage-foreign")) status.storage.media=Media::no_catalog;
            else status.storage.media=Media::rejected;
            p=&status;
        }
        else if(!strcmp(argv[2],"gate")) p=&status;
        else if(!strcmp(argv[2],"no-controller")) { status.dma_safe=true;p=&status; }
        auto pixels=frame(s,w,h,p);
        FILE* f=fopen(argv[4],"wb"); assert(f);
        // The guest starts from zero-filled framebuffer RAM, so do not include host canary.
        for(unsigned y=0;y<h;++y)
            for(unsigned x=w;x<w+32;++x) pixels[y*(w+32)+x]=0;
        assert(fwrite(pixels.data(),4,pixels.size(),f)==pixels.size());
        assert(fclose(f)==0);
        return 0;
    }
    State s;
    assert(key(s,Key::up) && s.selected==3);
    assert(key(s,Key::down) && s.selected==0);
    for(unsigned i:{0u,3u}) {
        s.selected=i;
        assert(key(s,Key::play));
        assert(s.page==Page::details);
        assert(!key(s,Key::enter)); // all physical boot actions remain gated
        assert(key(s,Key::escape) && s.page==Page::menu);
    }
    assert(key(s,Key::escape) && s.page==Page::diagnostics);
    assert(key(s,Key::escape) && s.page==Page::menu);
    for(unsigned i:{1u,2u,4u,5u,99u}) {
        assert(!boot_target(i));
        s.selected=i;
        assert(key(s,Key::down) && s.selected==3);
    }
    s={};
    ReportState rs;
    Key k;
    uint8_t press[5]={0x25,0x87,0xee,0x83,0x0d};
    assert(report(Kind::infrared,rs,press,5,10,k) && key(s,k) && s.selected==3);
    press[4]=5;
    assert(report(Kind::infrared,rs,press,5,120,k) && key(s,k) && s.page==Page::details);
    uint8_t repeat[5]={0x26,0,0,0,0};
    assert(!report(Kind::infrared,rs,repeat,5,230,k));
    press[4]=3;
    assert(report(Kind::infrared,rs,press,5,250,k) && key(s,k) && s.page==Page::menu);
    press[3]=0x82;press[4]=0x0d;
    assert(!report(Kind::infrared,rs,press,5,300,k) && s.selected==3);
    assert(frame(s,640,480)!=frame(State{},640,480));
    auto b=boot(640,480);
    uint32_t tiny[4]{};
    assert(!render(s,b,tiny,sizeof tiny));
    b.video.pitch=4;
    assert(!render(s,b,tiny,sizeof tiny));
    (void)frame(s,1280,720);
    State m;
    assert(!mouse(m,0x40000000,1280,720)&&m.pointer);
    m.mx=200;m.my=130;
    assert(!mouse(m,0x40010000,1280,720)&&m.page==Page::details&&m.selected==0);
    m.my=290; // held button cannot confirm
    assert(!mouse(m,0x40010000,1280,720));
    assert(!mouse(m,0x40000000,1280,720));
    assert(mouse(m,0x40010000,1280,720));
    assert(!mouse(m,0x40020000,1280,720)&&m.page==Page::menu);
    m.mx=200;m.my=500;
    assert(!mouse(m,0x40000000,1280,720)&&m.selected==3);
    assert(!mouse(m,0x40010000,1280,720)&&m.page==Page::details&&m.selected==3);
    assert(!mouse(m,0x40000000,1280,720));
    assert(!mouse(m,0x40010000,1280,720)); // no resident launch for Brassyn
    assert(!mouse(m,0x40020000,1280,720)&&m.page==Page::menu);
    m.mx=1279;m.my=719;
    assert(!mouse(m,0x40007f7f,1280,720)&&m.mx==1279&&m.my==719);
    (void)frame(m,1280,720);
    // Compare each incremental frame to a freshly rendered reference.
    // A sentinel outside the cursor/row bounds also detects accidental full redraws.
    for(unsigned w:{640u,1280u}){
        unsigned h=w==640?480:720;
        auto info=boot(w,h);
        InputStatus usb{};usb.controllers=1;usb.keyboards=1;usb.mice=1;usb.resident_ready=true;
        State old{};
        auto pix=frame(old,w,h,&usb);
        auto apply=[&](State next,bool changed=false,bool full=false){
            if(!full)pix[0]=pad;
            assert(update(old,next,info,pix.data(),pix.size()*4,&usb,changed));
            auto expected=frame(next,w,h,&usb);
            if(!full){assert(pix[0]==pad);pix[0]=expected[0];}
            assert(pix==expected);
            old=next;
        };
        State next=old;next.pointer=true;next.mx=200;next.my=120;apply(next);
        for(unsigned i=0;i<80;++i){
            next=old; next.mx=200+i;next.my=120+i%4;apply(next);
        }
        next=old;next.selected=3;apply(next);
        next=old;next.mx=w-1;next.my=h-1;apply(next);
        next=old;next.mx=0;next.my=40;apply(next);
        next=old;next.mx=200;next.my=130;next.page=Page::details;next.selected=0;apply(next,false,true);
        next=old;next.mx=202;next.my=133;apply(next);
        next=old;next.buttons=1;apply(next); // unchanged visual state
        usb.resident_failed=true;apply(next,true,true);
        next=old;next.page=Page::menu;apply(next,false,true);
        next=old;next.pointer=false;apply(next);
    }
    puts("PASS: incremental frames match full render; untouched pixel and pitch canaries");
    puts("PASS: pointer bounds, explicit fresh-click confirmation and back");
    puts("PASS: two-target menu, disabled handoffs, remote report to menu integration, diagnostics and pitch bounds");
}
