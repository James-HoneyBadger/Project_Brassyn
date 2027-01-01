// SPDX-License-Identifier: GPL-3.0-only
#include "menu.hpp"

namespace hbboot {
namespace {
constexpr unsigned count = 2;
constexpr unsigned target_ids[count] = {unsigned(Target::mellivora), unsigned(Target::brassyn)};
constexpr unsigned row_for(unsigned target) { return target == target_ids[1] ? 1 : 0; }
constexpr Entry entries[count] = {
    {"Mellivora/OS", "Native x86 operating system", "Kernel handoff not qualified"},
    {"HB Brassyn", "Windows 2000 enhanced", "NTATV adapter not qualified"}
};
constexpr uint32_t bg=0x00111b25, card=0x00202e39, selected=0x00394e60,
                   gold=0x00f2c45d, white=0x00e9eff4, muted=0x00a0b1c0;

// All painting is clipped, including the background. Pointer restoration
// is reconstructed from menu state; no reads from slow GPU framebuffer RAM.
struct Canvas : atv_console {
    unsigned left{},top{},right{},bottom{};
};
void rect(Canvas& c, unsigned x, unsigned y, unsigned w, unsigned h, uint32_t color) {
    if (x>=c.right || y>=c.bottom) return;
    unsigned endx=w>c.right-x?c.right:x+w;
    unsigned endy=h>c.bottom-y?c.bottom:y+h;
    if(x<c.left)x=c.left;
    if(y<c.top)y=c.top;
    for (unsigned j=y; j<endy; ++j)
        for (unsigned i=x; i<endx; ++i) c.pixels[j*c.stride+i]=color;
}
void text(Canvas& c, unsigned x, unsigned y, const char* s, unsigned scale, uint32_t color) {
    while (*s && x < c.width && 6*scale <= c.width-x) {
        for (unsigned row=0; row<7; ++row) {
            unsigned bits=atv_glyph(*s,row);
            for (unsigned col=0; col<5; ++col)
                if (bits & (16u>>col)) rect(c,x+col*scale,y+row*scale,scale,scale,color);
        }
        ++s; x+=6*scale;
    }
}
void number(Canvas& c,unsigned x,unsigned y,unsigned value,unsigned scale,uint32_t color) {
    char buf[11]; unsigned pos=sizeof buf-1; buf[pos]=0;
    do { buf[--pos]=char('0'+value%10); value/=10; } while(value);
    text(c,x,y,buf+pos,scale,color);
}
}
const Entry& entry(Target target) {
    unsigned i=unsigned(target);
    return entries[row_for(i)];
}

bool key(State& s, Key k) {
    if (!boot_target(s.selected)) s.selected=target_ids[0];
    if (s.page != Page::menu) {
        if (k==Key::escape || k==Key::left) { s.page=Page::menu; return true; }
        return false; // No implicit boot, even on repeated select.
    }
    switch(k) {
    case Key::up: case Key::down: s.selected=target_ids[1-row_for(s.selected)]; return true;
    case Key::right: case Key::enter: case Key::play:
        s.page=Page::details;
        return true;
    case Key::escape: s.page=Page::diagnostics; return true;
    default: return false;
    }
}
bool mouse(State& s,unsigned event,unsigned width,unsigned height) {
    if(width<640||height<480||!(event&0x40000000u))return false;
    if(!s.pointer){s.mx=width/2;s.my=height/2;s.pointer=true;}
    auto clamp=[](int v,unsigned limit){return v<0?0u:unsigned(v)>=limit?limit-1:unsigned(v);};
    s.mx=clamp(int(s.mx)+int(int8_t(event)),width);
    s.my=clamp(int(s.my)+int(int8_t(event>>8)),height);
    unsigned buttons=(event>>16)&7, fresh=buttons&~s.buttons;
    s.buttons=buttons;
    const unsigned x=width/20,y=height/20,w=width-2*x,t=width>=1000?3:2;
    const unsigned top=y+8*(t+1)+8*t+19,bottom=height-y-58;
    if(fresh&2){if(s.page!=Page::menu)key(s,Key::left);return false;}
    if(s.page==Page::menu&&s.mx>=x&&s.mx<x+w&&s.my>=top&&s.my<bottom){
        unsigned h=(bottom-top)/count,row=(s.my-top)/h;
        if(row<count&&(s.my-top)%h<h-4){
            s.selected=target_ids[row];
            if(fresh&1)key(s,Key::enter);
        }
        return false;
    }
    return (fresh&1)&&s.page==Page::details&&s.selected==0&&
           s.mx>=x+16&&s.mx<x+w-16&&s.my>=top+172&&s.my<top+206;
}
namespace {
constexpr unsigned cursor_w=12,cursor_h=17;
void cursor(Canvas& c,const State& s){
    if(!s.pointer||s.mx>=c.width||s.my>=c.height)return;
    for(unsigned j=0;j<cursor_h;++j){
        unsigned n=j<12?j+1:4;
        for(unsigned i=0;i<n;++i)
            rect(c,s.mx+i,s.my+j,1,1,(i==0||i==n-1||j==16)?0u:0x00ffffffu);
    }
}
bool canvas(Canvas& c,const State& s,const atv_boot_info& boot,
            volatile uint32_t* pixels,size_t capacity){
    if(!boot_target(s.selected)||boot.video.width<640||boot.video.height<480||
       !atv_console_init(&c,&boot.video,pixels,capacity))return false;
    c.left=c.top=0;c.right=c.width;c.bottom=c.height;
    return true;
}
void row(Canvas& c,const State& s,unsigned i,unsigned x,unsigned top,
         unsigned w,unsigned h,unsigned t) {
    unsigned yy=top+i*h;
    bool active=target_ids[i]==s.selected;
    rect(c,x,yy,w,h-4,active?selected:card);
    if(active)rect(c,x,yy,5,h-4,gold);
    text(c,x+16,yy+5,entries[i].title,t,active?gold:white);
    text(c,x+16,yy+7*t+9,entries[i].summary,t-1,muted);
}
void scene(Canvas& c,const State& s,const atv_boot_info& boot,const InputStatus* usb) {
    rect(c,0,0,c.width,c.height,bg);
    const unsigned x=c.width/20, y=c.height/20, w=c.width-2*x,
                   t=c.width>=1000?3:2;
    text(c,x,y,"HONEY BADGER COMPUTER",t+1,gold);
    text(c,x,y+8*(t+1)+5,"HB_BOOT - APPLE TV 1",t,muted);
    unsigned top=y+8*(t+1)+8*t+19, bottom=c.height-y-58;
    rect(c,x,top-9,w,2,gold);
    if(s.page==Page::menu) {
        unsigned h=(bottom-top)/count;
        for(unsigned i=0;i<count;++i)row(c,s,i,x,top,w,h,t);
    } else {
        rect(c,x,top,w,bottom-top,card);
        if(s.page==Page::details) {
            const Entry& e=entry(static_cast<Target>(s.selected));
            text(c,x+16,top+16,e.title,t,gold);
            text(c,x+16,top+52,e.summary,t,white);
            text(c,x+16,top+89,usb&&usb->resident_ready&&s.selected==0?(usb->persistent_g3?"PERSISTENT G3 - QEMU ONLY":"RAM-ONLY NATIVE HANDOFF"):e.detail,t,muted);
            {
                const bool resident=usb&&usb->resident_ready&&s.selected==0;
                const bool confirm=usb && !(usb->persistent_g3&&s.selected==0) && usb->handoff_research && usb->storage_count==1 &&
                    usb->storage.media==adapters::Media::catalog &&
                    usb->storage.targets[s.selected]==adapters::Result::available;
                text(c,x+16,top+116,resident?"ENTER AGAIN - VERIFY AND BOOT":confirm?"PLAY AGAIN - VERIFY AND HANDOFF":
                      "BOOT DISABLED - RESEARCH BUILD",t-1,gold);
                const char* check=resident?(usb->resident_failed?"HANDOFF REFUSED - MEMORY OR PAYLOAD":(usb->persistent_g3?"HBFS FIXTURE ONLY - WRITE ENABLED":"RAM ONLY - ORIGINAL DISK UNTOUCHED")):"No drive access or OS handoff";
                if(usb && usb->storage_count&&!(resident&&usb->resident_failed)) {
                    using adapters::Result;
                    auto result=usb->storage.targets[s.selected];
                    check=usb->storage.media!=adapters::Media::catalog?"CATALOG UNAVAILABLE":
                        result==Result::headers_ok?"HEADERS OK - NOT BOOTABLE":
                        result==Result::abi_pending?"HEADER OK - ABI PENDING":
                        result==Result::invalid?(usb->handoff_research?"PAYLOAD VERIFICATION FAILED":"INVALID PAYLOAD HEADER"):
                        result==Result::available?"FULL VERIFICATION REQUIRED":
                        result==Result::verified_abi_pending?"SHA256 OK - ABI PENDING":"PAYLOAD NOT PRESENT";
                }
                text(c,x+16,top+136,check,t-1,white);
                if(resident&&s.pointer){rect(c,x+16,top+172,w-32,34,selected);text(c,x+24,top+180,"CLICK TO VERIFY AND BOOT",t-1,gold);}
            }
        } else {
            text(c,x+16,top+16,"SYSTEM DIAGNOSTICS",t,gold);
            text(c,x+16,top+48,"DISPLAY WIDTH",t,white);
            number(c,x+20+15*6*t,top+48,c.width,t,muted);
            text(c,x+16,top+75,"DISPLAY HEIGHT",t,white);
            number(c,x+20+15*6*t,top+75,c.height,t,muted);
            text(c,x+16,top+102,"EFI MAP METADATA",t,white);
            text(c,x+20+17*6*t,top+102,atv_map_metadata_valid(&boot)?"VALID":"UNKNOWN",t,muted);
            text(c,x+16,top+140,"Internal disk untouched by HB_BOOT",t-1,gold);
            const char* media="No storage commands implemented";
            if(usb && usb->storage_count) {
                using adapters::Media;
                media=usb->storage_count>1?"MULTIPLE DISKS - REJECTED":
                    usb->storage.media==Media::catalog?(usb->internal_catalog?"ATA CATALOG READ ONLY - OK":"USB CATALOG READ ONLY - OK"):
                    usb->storage.media==Media::no_catalog?"NO HB_BOOT CATALOG":"USB READ OR CATALOG FAILED";
            }
            text(c,x+16,top+160,media,t-1,white);
        }
    }
    const unsigned f=bottom+5;
    if(usb) {
        text(c,x,f,"UHCI",t-1,muted); number(c,x+35*t,f,usb->controllers,t-1,white);
        text(c,x+52*t,f,"IR",t-1,muted); number(c,x+72*t,f,usb->receivers,t-1,white);
        text(c,x+90*t,f,"KBD",t-1,muted); number(c,x+118*t,f,usb->keyboards,t-1,white);
        text(c,x+136*t,f,"HUB",t-1,muted); number(c,x+164*t,f,usb->hubs,t-1,white);
        if(!usb->controllers) text(c,x+190*t,f,usb->dma_safe?"NO UHCI":"DMA GATE REJECTED",t-1,gold);
        else if(usb->storage_count) text(c,x+190*t,f,usb->storage.media==adapters::Media::catalog?(usb->internal_catalog?"ATA READ ONLY":"USB READ ONLY"):"STORAGE REJECTED",t-1,gold);
    } else text(c,x,f,"HDMI ONLY - SAFE HALT",t-1,gold);
    text(c,x,f+20,s.page==Page::menu?"UP/DOWN SELECT - PLAY DETAILS - MENU DIAGNOSTICS":"MENU / LEFT BACK",t-1,white);
    cursor(c,s);
}
void dirty(Canvas& c,const State& s,const atv_boot_info& boot,const InputStatus* usb,
           unsigned x,unsigned y,unsigned w,unsigned h) {
    if(x>=c.width||y>=c.height)return;
    c.left=x;c.top=y;
    c.right=x+(w>c.width-x?c.width-x:w);
    c.bottom=y+(h>c.height-y?c.height-y:h);
    scene(c,s,boot,usb);
    c.left=c.top=0;c.right=c.width;c.bottom=c.height;
}
}
bool render(const State& s,const atv_boot_info& boot,volatile uint32_t* pixels,
            size_t capacity,const InputStatus* usb) {
    Canvas c;
    if(!canvas(c,s,boot,pixels,capacity))return false;
    scene(c,s,boot,usb);
    return true;
}
bool update(const State& previous,const State& s,const atv_boot_info& boot,
            volatile uint32_t* pixels,size_t capacity,const InputStatus* usb,bool status_changed) {
    Canvas c;
    if(!canvas(c,s,boot,pixels,capacity)||!boot_target(previous.selected))return false;
    // Page transitions and status changes are infrequent. Keep them accurate;
    // pointer events alone never clear the whole screen.
    if(status_changed||s.page!=previous.page||
       (s.page!=Page::menu&&(s.selected!=previous.selected||s.pointer!=previous.pointer))){
        scene(c,s,boot,usb);
        return true;
    }
    if(s.page==Page::menu&&s.selected!=previous.selected){
        unsigned x=c.width/20,y=c.height/20,t=c.width>=1000?3:2;
        unsigned top=y+8*(t+1)+8*t+19,bottom=c.height-y-58,h=(bottom-top)/count;
        row(c,s,row_for(previous.selected),x,top,c.width-2*x,h,t);
        row(c,s,row_for(s.selected),x,top,c.width-2*x,h,t);
        cursor(c,s);
    }
    if(s.pointer!=previous.pointer||s.mx!=previous.mx||s.my!=previous.my){
        if(previous.pointer)dirty(c,s,boot,usb,previous.mx,previous.my,cursor_w,cursor_h);
        cursor(c,s);
    }
    return true;
}
}
