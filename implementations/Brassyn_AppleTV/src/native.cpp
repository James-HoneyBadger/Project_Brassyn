// SPDX-License-Identifier: GPL-3.0-only
#include "native.hpp"
extern "C" {
#include "native/plan.h"
extern char atv_image_end,atv_thunk_start,atv_thunk_end,atv_thunk_gdt;
extern char hb_vega_start,hb_vega_end,hb_ntatv_start,hb_ntatv_end;
[[noreturn]] void atv_enter_relocated(uint32_t entry,uint32_t params);
}
namespace hbboot::native {
namespace {
atv_plan plan __attribute__((section(".data")))={};
uint32_t address(const void* p){return uint32_t(reinterpret_cast<uintptr_t>(p));}
void copy(uint32_t dst,const void* from,uint32_t n){
    auto* d=reinterpret_cast<uint8_t*>(dst);auto* s=static_cast<const uint8_t*>(from);
    while(n--)*d++=*s++;
}
[[noreturn]] void halt(){for(;;)asm volatile("cli; hlt");}
}
bool prepare(const atv_boot_info& info,uint32_t args,unsigned target,
             const payload::Record& r,adapters::Read read,void* ctx,Prepared& out,payload::ReadBlocks burst){
    out={};
    uint32_t cr0;asm volatile("mov %%cr0,%0":"=r"(cr0));
    if((cr0&0x80000001u)!=1||target>3||!r.present)return false;
    // Use the proven Mellivora conservative layout planner for all targets.
    // For a single extent, split the requested scratch size into the
    // planner's 4+12 MiB budgeting windows; only the planner is reused.
    uint32_t k=r.image.bytes,a=r.archive.bytes;
    if(target!=0){
        if((target==1||target==2)&&k>info.kernel_bytes)return false; // retain loader ownership
        if(k>ATV_KERNEL_MAX){a=k-ATV_KERNEL_MAX;k=ATV_KERNEL_MAX;}
        if(a<12)a=12;
    }
    if(atv_plan_build(&info,args,address(&atv_image_end),k,a,
        reinterpret_cast<const uint8_t*>(info.map_addr),info.map_bytes,&plan)!=ATV_PLAN_OK)return false;
    uint32_t base=plan.scratch+ATV_SCRATCH_META;
    auto* image=reinterpret_cast<uint8_t*>(base);
    auto* archive=image+r.image.bytes;
    if(!payload::stage(read,ctx,r.image,image,plan.scratch_size-ATV_SCRATCH_META,burst) ||
       (target==0&&!payload::stage(read,ctx,r.archive,archive,
                          plan.scratch_size-ATV_SCRATCH_META-r.image.bytes,burst)) ||
       !payload::candidate(target,r,image,target==0?archive:nullptr))return false;
    // The legacy G1 payload must never receive a relocated root. G2 is
    // reserved for the matching kernel ABI; old images fail closed.
    if(target==0 && (image[9]=='3'||(plan.root!=ATV_ROOT_BASE && image[9]!='2')))return false;
    out={base,r.image.bytes,address(archive),r.archive.bytes};
    return true;
}
[[noreturn]] void launch(unsigned target,const atv_boot_info& info,uint32_t args,const Prepared& p){
    uint32_t base=plan.scratch;
    if(target==1||target==2){
        uint32_t size=address(&hb_vega_end)-address(&hb_vega_start);
        if(!size||size>0x400)halt();
        const uint32_t transfer[3]={p.base,p.bytes,args};
        copy(base,&hb_vega_start,size);copy(base+0x400,transfer,sizeof transfer);
        atv_enter_relocated(base,base+0x400);
    }
    if(target==3){
        adapters::NTLayout layout;
        if(!adapters::ntatv_layout(reinterpret_cast<const uint8_t*>(p.base),p.bytes,layout))halt();
        uint32_t size=address(&hb_ntatv_end)-address(&hb_ntatv_start);
        if(!size||size>0x400)halt();
        // FreeLoader needs a conventional descriptor starting beyond its
        // mapped PE. Project the validated planner ranges, reserving the
        // entire live window, relocation scratch and firmware metadata.
        // This launch path remains QEMU-only.
        struct Descriptor {
            uint32_t type,pad;
            uint64_t physical,virtual_address,pages,attributes,tail;
        } __attribute__((packed));
        static_assert(sizeof(Descriptor)==48,"EFI descriptor stride");
        constexpr uint32_t map_offset=0x1000;
        if(!plan.count||plan.count>ATV_E820_MAX||
           plan.count*sizeof(Descriptor)>ATV_SCRATCH_META-map_offset)halt();
        auto* map=reinterpret_cast<Descriptor*>(base+map_offset);
        bool usable=false;
        for(uint32_t i=0;i<plan.count;++i){
            const auto& e=plan.e820[i];
            if((e.start|e.length)&4095u)halt();
            map[i]={e.type==1?7u:0u,0,e.start,0,e.length/4096,0,0};
            if(e.type==1&&e.start>=uint64_t(layout.address)+layout.memory_bytes&&
               e.length/4096>plan.count*24u)usable=true;
        }
        if(!usable)halt();
        auto* fields=reinterpret_cast<uint32_t*>(args+1028);
        fields[0]=base+map_offset;
        fields[1]=plan.count*sizeof(Descriptor);
        fields[2]=sizeof(Descriptor);
        fields[3]=1;
        const uint32_t transfer[6]={p.base+layout.offset,layout.file_bytes,
            layout.address,layout.memory_bytes,layout.entry,args};
        copy(base,&hb_ntatv_start,size);copy(base+0x400,transfer,sizeof transfer);
        atv_enter_relocated(base,base+0x400);
    }
    if(target!=0)halt();
    uint32_t size=address(&atv_thunk_end)-address(&atv_thunk_start);
    uint32_t gdt=address(&atv_thunk_gdt)-address(&atv_thunk_start);
    if(!size||size>0x400||gdt>size||size-gdt<24||plan.count*sizeof(atv_e820)>0x3000)halt();
    atv_handoff_info boot={0,plan.count,base+ATV_E820_OFFSET,1,
        ATV_ARC_BASE,p.archive_bytes,plan.root,ATV_ROOT_SECTORS,p.bytes,0,0x5241564du,
        ATV_PLATFORM,info.video.base,info.video.pitch,info.video.width,info.video.height,info.video.depth,
        0,base,plan.scratch_size};
    atv_transfer transfer={p.base,p.bytes,p.archive,p.archive_bytes,base+0x800,
        sizeof boot,base+ATV_SCRATCH_META,23,base+gdt};
    copy(base,&atv_thunk_start,size);copy(base+0x400,&transfer,sizeof transfer);
    copy(base+0x800,&boot,sizeof boot);
    copy(base+ATV_E820_OFFSET,plan.e820,plan.count*sizeof(atv_e820));
    atv_enter_relocated(base,base+0x400);
}
}
