// SPDX-License-Identifier: GPL-3.0-only
// Private emulator research: the original NTATV MachVtbl calls these hooks.
#include "uhci.hpp"
#include "ehci.hpp"
using namespace hbboot;
static InputStatus status{};
static unsigned phase, next, second;
static void marker(char c){asm volatile("outb %0,$0xe9"::"a"(c));}
static bool initialize(){
    if(phase) return phase==1;
    phase=2;
    uint32_t addr=*reinterpret_cast<volatile uint32_t*>(0x110200);
    atv_boot_info info{};
    if(!atv_ram_range(addr,ATV_BOOTARGS_BYTES) ||
       !atv_decode_bootargs(reinterpret_cast<const uint8_t*>(addr),ATV_BOOTARGS_BYTES,&info))
        return false;
    if(usb::dma_probe(info,addr).result!=ATV_DMA_OK ||
       ehci::dma_probe(info,addr).result!=ATV_DMA_OK){marker('g');return false;}
    input::set_pointer_mode(true);
    bool high=ehci::start(info,addr), low=usb::start(info,addr,status);
    ehci::append(status);
    if(!high||!low||!status.hubs||!status.keyboards||!status.mice){
        ehci::quiesce();usb::quiesce();marker('f');return false;
    }
    phase=1;marker('K');return true;
}
extern "C" unsigned hb_console_hit(){
    if(next||second)return 1;
    if(!initialize())return 0;
    Key event{};
    bool found=usb::poll(event,status);
    if(!found)found=ehci::poll(event);
    ehci::append(status);
    if(!found||!status.hubs||!status.keyboards||!status.mice)return 0;
    switch(event){
        case Key::up: second=0x48;break;
        case Key::down: second=0x50;break;
        case Key::left: second=0x4b;break;
        case Key::right: second=0x4d;break;
        case Key::enter: next=13;break;
        case Key::escape: next=27;break;
        case Key::step: next=32;break;
        default:
            if(unsigned(event)==0x241)second=0x42;
            if(unsigned(event)==0x24a)second=0x47;
            if(unsigned(event)==0x24d)second=0x4f;
            if(unsigned(event)==0x22b)next=9;
            if(unsigned(event)==0x22a)next=8;
            break;
    }
    return next||second;
}
extern "C" int hb_console_get(){
    while(!hb_console_hit())asm volatile("pause");
    if(next){int k=next;next=0;return k;}
    int k=second;second=0;next=k;return 0; // extended prefix
}
extern "C" void hb_console_stop(){
    if(phase==1){
        bool high=ehci::quiesce(), low=usb::quiesce();
        if(!high||!low){marker('!');for(;;)asm volatile("cli;hlt");}
        marker('Q');phase=2;
    }
    reinterpret_cast<void(*)()>(0x112130)();
}
