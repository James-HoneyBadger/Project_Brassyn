// SPDX-License-Identifier: GPL-3.0-only
#include "resident.hpp"
#include "uhci.hpp"
#include "ehci.hpp"
#include "payload.hpp"
#ifdef HB_BOOT_G3_MULTIBOOT_QEMU
#include "internal_qemu.hpp"
#elif defined(HB_BOOT_INTERNAL_PHYSICAL)
#include "internal_physical.hpp"
#endif
#ifdef HB_BOOT_PERSIST_QEMU
#include "persistent_qemu.hpp"
#endif
extern "C" {
#include "native/resident.h"
extern char atv_image_end;
extern const uint8_t g3_kernel[],g3_kernel_end[],g3_archive[],g3_archive_end[],g3_hashes[];
[[noreturn]] void g3_enter();
}
namespace hbboot::resident {
namespace {
InputStatus resident_status __attribute__((section(".data")))={};
atv_plan plan __attribute__((section(".data")))={};
uint32_t phys(const void* p){return uint32_t(reinterpret_cast<uintptr_t>(p));}
void copy(uint32_t dst,const void* source,uint32_t size){
    auto* d=reinterpret_cast<uint8_t*>(dst);auto* s=static_cast<const uint8_t*>(source);
    while(size--)*d++=*s++;
}
}
extern "C" unsigned g3_poll(){
    Key key{};
    bool got=usb::poll(key,resident_status);
    if(!got)got=ehci::poll(key);
    if(!got)return 0;
    unsigned event=unsigned(key);
    if(event&0x40000000u)return event;
    return event>=0x100&&event<0x180?event-0x100:0;
}
bool launch(const atv_boot_info& info,uint32_t args,InputStatus status){
    if(!status.keyboards)return false;
#if defined(HB_BOOT_G3_MULTIBOOT_QEMU) || defined(HB_BOOT_INTERNAL_PHYSICAL)
    uint32_t ks=0,as=0;
#else
    uint32_t ks=phys(g3_kernel_end)-phys(g3_kernel),as=phys(g3_archive_end)-phys(g3_archive);
    if(ks<10||ks>ATV_KERNEL_MAX||as<12||as>ATV_ARC_MAX||
        !payload::equal(g3_kernel,reinterpret_cast<const uint8_t*>("\xeb\x08MVATV1G3"),10))return false;
    uint8_t digest[32];payload::sha256(g3_kernel,ks,digest);
    if(!payload::equal(digest,g3_hashes,32))return false;
    payload::sha256(g3_archive,as,digest);
    if(!payload::equal(digest,g3_hashes+32,32)||!payload::archive_matches(g3_kernel,ks,g3_archive,as))return false;
#endif
    if(atv_plan_resident(&info,args,phys(&atv_image_end),
       reinterpret_cast<const uint8_t*>(info.map_addr),info.map_bytes,&plan)!=ATV_PLAN_OK)return false;
    if(plan.count*sizeof(atv_e820)>ATV_G3_SCRATCH_BYTES-ATV_E820_OFFSET)return false;
#ifdef HB_BOOT_G3_MULTIBOOT_QEMU
    if(!internal::load_g3(reinterpret_cast<uint8_t*>(ATV_G3_KERNEL),ATV_KERNEL_MAX,
                          reinterpret_cast<uint8_t*>(ATV_G3_ARCHIVE),ATV_ARC_MAX,ks,as))return false;
#elif defined(HB_BOOT_INTERNAL_PHYSICAL)
    if(!physical::load_g3(reinterpret_cast<uint8_t*>(ATV_G3_KERNEL),ATV_KERNEL_MAX,
                          reinterpret_cast<uint8_t*>(ATV_G3_ARCHIVE),ATV_ARC_MAX,ks,as))return false;
#endif
    atv_handoff_info boot={0,plan.count,plan.scratch+ATV_E820_OFFSET,1,
        ATV_G3_ARCHIVE,as,plan.root,ATV_ROOT_SECTORS,ks,0,0x5241564du,
        ATV_PLATFORM,info.video.base,info.video.pitch,info.video.width,info.video.height,info.video.depth,
        0,plan.scratch,plan.scratch_size};
#ifdef HB_BOOT_PERSIST_QEMU
    if(!persistent::setup())return false;
#endif
#if !defined(HB_BOOT_G3_MULTIBOOT_QEMU) && !defined(HB_BOOT_INTERNAL_PHYSICAL)
    copy(ATV_G3_KERNEL,g3_kernel,ks);copy(ATV_G3_ARCHIVE,g3_archive,as);
#endif
    copy(plan.scratch+ATV_E820_OFFSET,plan.e820,plan.count*sizeof(atv_e820));
    copy(ATV_G3_BOOTINFO,&boot,sizeof boot);
    const uint32_t callbacks[2]={phys(reinterpret_cast<const void*>(&g3_poll)),phys(&atv_image_end)};
    copy(ATV_G3_BOOTINFO+0x90,callbacks,sizeof callbacks);
#ifdef HB_BOOT_PERSIST_QEMU
    const uint32_t disk_callbacks[3]={phys(reinterpret_cast<const void*>(&persistent::disk_transfer)),1048576,0x51544150};
    copy(ATV_G3_BOOTINFO+0x98,disk_callbacks,sizeof disk_callbacks);
#endif
    resident_status=status;
    input::set_text_mode(true);
    g3_enter();
}
}
