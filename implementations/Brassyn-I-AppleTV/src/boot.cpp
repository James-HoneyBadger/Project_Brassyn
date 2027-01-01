// SPDX-License-Identifier: GPL-3.0-only
#include "menu.hpp"
#ifdef HB_BOOT_INTERNAL_PHYSICAL
#include "internal_physical.hpp"
static void physical_status(hbboot::InputStatus& s){
    s.storage=hbboot::physical::inspection();s.storage_count=1;s.internal_catalog=true;
    s.resident_ready=s.keyboards&&s.storage.targets[0]==hbboot::adapters::Result::available;
}
#endif
#ifdef HB_BOOT_USB
#include "uhci.hpp"
#include "input.hpp"
#ifdef HB_BOOT_EHCI
#include "ehci.hpp"
#ifdef HB_BOOT_PHYSICAL_DIAG
#include "diagnostics.hpp"
#ifdef HB_BOOT_RESIDENT
#include "resident.hpp"
#endif
#endif
#endif
#endif
extern "C" void probe_main(uint32_t address) {
    atv_boot_info info;
    uint32_t span;
    if ((address & 3u) || !atv_ram_range(address, ATV_BOOTARGS_MIN) ||
        !atv_decode_bootargs(reinterpret_cast<const uint8_t*>(address), ATV_BOOTARGS_MIN, &info) ||
        !atv_video_span(&info.video, &span)) return;
    auto pixels=reinterpret_cast<volatile uint32_t*>(info.video.base);
    hbboot::State state;
    if (!hbboot::render(state,info,pixels,span)) return;
#ifdef HB_BOOT_USB
    hbboot::usb::Status status;
#ifdef HB_BOOT_EHCI
#ifdef HB_BOOT_PHYSICAL_DIAG
    // Preflight both pools before *either* controller is touched. Automatic
    // diagnostic screen on rejection; never relax the ownership gate.
    const auto u=hbboot::usb::dma_probe(info,address);
    const auto e=hbboot::ehci::dma_probe(info,address);
    if(u.result!=ATV_DMA_OK||e.result!=ATV_DMA_OK) {
        hbboot::dma_diagnostics(info,address,u,e,pixels,span);
        return;
    }
#endif
    // Route EHCI root ports before enumerating the UHCI companions.
#ifdef HB_BOOT_G3_MULTIBOOT_QEMU
    // Legacy relocated adapters only quiesce UHCI; do not enable EHCI here.
    bool high=false;
#else
    bool high=hbboot::ehci::start(info,address);
#endif
#endif
    bool ready=hbboot::usb::start(info,address,status);
#ifdef HB_BOOT_EHCI
    hbboot::ehci::append(status);
    ready=ready||high;
    if(high)status.dma_safe=true;
#endif
#ifdef HB_BOOT_RESIDENT
#ifdef HB_BOOT_G3_MULTIBOOT_QEMU
    status.resident_ready=status.keyboards&&status.internal_catalog&&status.storage_count==1&&
        status.storage.targets[0]==hbboot::adapters::Result::available;
    status.persistent_g3=true;
#else
#ifdef HB_BOOT_INTERNAL_PHYSICAL
    physical_status(status);
#else
    status.resident_ready=status.keyboards!=0;
#endif
#endif
#ifdef HB_BOOT_INTERNAL_PHYSICAL
    hbboot::physical::open();physical_status(status);
#endif
    hbboot::input::set_pointer_mode(true);
#endif
    hbboot::render(state,info,pixels,span,&status);
    if (!ready) return;
    for (;;) {
        hbboot::Key event;
        auto before=status;
        auto previous=state;
        bool received=hbboot::usb::poll(event,status);
#ifdef HB_BOOT_EHCI
        if(!received)received=hbboot::ehci::poll(event);
        hbboot::ehci::append(status);
#endif
        bool redraw=false;
#ifdef HB_BOOT_RESIDENT
    #ifdef HB_BOOT_G3_MULTIBOOT_QEMU
    status.resident_ready=status.keyboards&&status.internal_catalog&&status.storage_count==1&&
        status.storage.targets[0]==hbboot::adapters::Result::available;
    status.persistent_g3=true;
#else
#ifdef HB_BOOT_INTERNAL_PHYSICAL
    physical_status(status);
#else
    status.resident_ready=status.keyboards!=0;
#endif
#endif
        if(received&&(unsigned(event)&0x40000000u)){
            bool confirm=hbboot::mouse(state,unsigned(event),info.video.width,info.video.height);
            if(confirm&&status.resident_ready)status.resident_failed=!hbboot::resident::launch(info,address,status);
            redraw=true; received=false;
        }
        if(received&&state.page==hbboot::Page::details&&state.selected==0&&
           event==hbboot::Key::enter&&status.resident_ready){
            status.resident_failed=!hbboot::resident::launch(info,address,status);
            redraw=true;
        } else
#endif
#ifdef HB_BOOT_HANDOFF_QEMU
        if(received && state.page==hbboot::Page::details && hbboot::boot_target(state.selected) &&
#ifdef HB_BOOT_G3_MULTIBOOT_QEMU
           state.selected!=0 &&
#endif
           (event==hbboot::Key::enter||event==hbboot::Key::play) &&
           status.storage.targets[state.selected]==hbboot::adapters::Result::available) {
            hbboot::usb::confirm(info,address,state.selected,status);
            redraw=true;
        } else
#endif
        if(received)redraw=hbboot::key(state,event);
        bool status_changed=before.controllers!=status.controllers || before.receivers!=status.receivers ||
            before.keyboards!=status.keyboards || before.hubs!=status.hubs ||
            before.internal_catalog!=status.internal_catalog || before.storage_count!=status.storage_count || before.storage.media!=status.storage.media ||
            before.storage.targets[0]!=status.storage.targets[0] || before.storage.targets[1]!=status.storage.targets[1] ||
            before.storage.targets[2]!=status.storage.targets[2] || before.storage.targets[3]!=status.storage.targets[3] ||
            before.resident_ready!=status.resident_ready || before.resident_failed!=status.resident_failed ||
            before.handoff_research!=status.handoff_research || before.dma_safe!=status.dma_safe ||
            before.mice!=status.mice;
        if(redraw||status_changed)
            hbboot::update(previous,state,info,pixels,span,&status,status_changed);
        if (!status.controllers) return;
        asm volatile("pause");
    }
#endif
}
