// SPDX-License-Identifier: GPL-3.0-only
#include "input.hpp"
static constexpr uint32_t base=0x05400000, limit=0x05500000;
extern "C" char atv_image_end;
extern "C" atv_dma_result atv_dma_check(const atv_boot_info* info,uint32_t args,
                                         uint32_t end,uint32_t dma,uint32_t bytes){
    if(!info||!atv_map_metadata_valid(info)||info->map_addr!=0x05301000 ||
       info->map_stride!=48||info->kernel_addr!=0x110000 ||
       !atv_ram_range(args,ATV_BOOTARGS_BYTES))return ATV_DMA_MAP_METADATA;
    if(end!=uint32_t(reinterpret_cast<uintptr_t>(&atv_image_end))||
       end<=base||end>limit||dma<base||dma>=end||!bytes||bytes>end-dma||
       (dma&4095))return ATV_DMA_POOL_RANGE;
    if(args<end&&args+ATV_BOOTARGS_BYTES>base)return ATV_DMA_ARGS_OVERLAP;
    unsigned covers=0;
    const auto* map=reinterpret_cast<const uint32_t*>(info->map_addr);
    for(unsigned i=0;i<info->map_bytes/48;++i,map+=12){
        uint64_t lo=uint64_t(map[2])|(uint64_t(map[3])<<32);
        uint64_t pages=uint64_t(map[6])|(uint64_t(map[7])<<32);
        if(!pages||pages>(UINT64_MAX>>12)||lo>UINT64_MAX-(pages<<12))return ATV_DMA_DESCRIPTOR;
        uint64_t hi=lo+(pages<<12);
        if(lo<end&&hi>base){
            if(map[0]||map[9]&0x80000000u||lo>base||hi<end)return ATV_DMA_MAP_TYPE;
            ++covers;
        }
    }
    return covers==1?ATV_DMA_OK:ATV_DMA_MAP_HOLE;
}
extern "C" int atv_dma_owned(const atv_boot_info* info,uint32_t args,uint32_t end,
                              uint32_t dma,uint32_t bytes){
    return atv_dma_check(info,args,end,dma,bytes)==ATV_DMA_OK;
}
