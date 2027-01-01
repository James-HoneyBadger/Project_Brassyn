/* SPDX-License-Identifier: GPL-3.0-only */
#include "resident.h"
#define PAGE 4096u
struct span { uint32_t lo, hi, free; };
static uint64_t read64(const uint8_t *p) {
    uint64_t v=0; for(unsigned i=0;i<8;++i)v|=(uint64_t)p[i]<<(i*8); return v;
}
static uint32_t read32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static int add_protected(struct span *s,unsigned *n,uint32_t lo,uint32_t bytes) {
    if(!atv_ram_range(lo,bytes))return 0;
    s[(*n)++]=(struct span){lo&~(PAGE-1),(lo+bytes+PAGE-1)&~(PAGE-1),0};
    return 1;
}
static int emit(struct atv_plan *p,uint32_t lo,uint32_t hi,unsigned type) {
    if(lo==hi)return 1;
    if(p->count&&p->e820[p->count-1].type==type){
        p->e820[p->count-1].length+=hi-lo;return 1;
    }
    if(p->count==ATV_E820_MAX)return 0;
    p->e820[p->count++]=(struct atv_e820){lo,hi-lo,type,1};return 1;
}
enum atv_plan_result atv_plan_resident(const struct atv_boot_info *info,
    uint32_t args,uint32_t image_end,const uint8_t *map,size_t map_size,
    struct atv_plan *out) {
    if(!out)return ATV_PLAN_BAD_INPUT;
    out->root=out->scratch=out->scratch_size=out->count=0;
    if(!info||!map||!atv_map_metadata_valid(info)||map_size!=info->map_bytes||
       info->kernel_addr!=ATV_IMAGE_BASE||
       !atv_ram_range(info->kernel_addr,info->kernel_bytes)||
       image_end<=ATV_IMAGE_BASE||image_end>info->kernel_addr+info->kernel_bytes||
       image_end>ATV_G3_KERNEL||(image_end&(PAGE-1)))return ATV_PLAN_BAD_INPUT;
    unsigned count=info->map_bytes/info->map_stride,n=0;
    if(!count||count>ATV_EFI_MAX)return ATV_PLAN_BAD_MAP;
    struct span spans[ATV_EFI_MAX+5];
    for(unsigned i=0;i<count;++i){
        const uint8_t *p=map+i*info->map_stride;
        uint64_t lo=read64(p+8),pages=read64(p+24);
        if(!pages||(lo&(PAGE-1))||pages>(UINT64_MAX>>12)||lo>UINT64_MAX-(pages<<12))
            return ATV_PLAN_BAD_MAP;
        uint64_t hi=lo+(pages<<12);
        if(lo>=ATV_RAM_LIMIT)continue;
        spans[n++]=(struct span){(uint32_t)lo,hi>ATV_RAM_LIMIT?ATV_RAM_LIMIT:(uint32_t)hi,
            read32(p)==7&&!(read64(p+32)>>63)};
    }
    if(!add_protected(spans,&n,info->kernel_addr,info->kernel_bytes)||
       !add_protected(spans,&n,args,ATV_BOOTARGS_BYTES)||
       !add_protected(spans,&n,info->map_addr,info->map_bytes))return ATV_PLAN_BAD_INPUT;
    if((info->tree_addr||info->tree_bytes)&&!add_protected(spans,&n,info->tree_addr,info->tree_bytes))
        return ATV_PLAN_BAD_INPUT;
    if(info->system_table&&info->system_table<ATV_RAM_LIMIT&&
       !add_protected(spans,&n,info->system_table,1))return ATV_PLAN_BAD_INPUT;
    /* Sweep all boundaries; a region is free only if exactly one
     * conventional descriptor covers it and no other descriptor or
     * protected allocation intersects. Overlays always stay reserved. */
    uint32_t cursor=ATV_G3_KERNEL,run=0,free_run=0;
    while(cursor<ATV_RAM_LIMIT){
        uint32_t next=ATV_RAM_LIMIT;unsigned covers=0,available=0;
        for(unsigned i=0;i<n;++i){
            if(spans[i].lo>cursor&&spans[i].lo<next)next=spans[i].lo;
            if(spans[i].hi>cursor&&spans[i].hi<next)next=spans[i].hi;
            if(spans[i].lo<=cursor&&cursor<spans[i].hi){++covers;available+=spans[i].free;}
        }
        int free=covers==1&&available==1;
        if(cursor<ATV_G3_ROOT_MIN&&!free)return ATV_PLAN_FIXED_CONFLICT;
        if(cursor<ATV_G3_ROOT_MIN&&next>ATV_G3_ROOT_MIN)next=ATV_G3_ROOT_MIN;
        if(cursor>=ATV_G3_ROOT_MIN){
            if(free){
                if(!free_run)run=cursor;
                free_run+=next-cursor;
                if(!out->root&&free_run>=ATV_G3_ROOT_BYTES){out->root=run;run+=ATV_G3_ROOT_BYTES;free_run-=ATV_G3_ROOT_BYTES;}
                if(out->root&&!out->scratch&&free_run>=ATV_G3_SCRATCH_BYTES){out->scratch=run;out->scratch_size=ATV_G3_SCRATCH_BYTES;break;}
            }else free_run=0;
        }
        cursor=next;
    }
    if(!out->root||!out->scratch)return ATV_PLAN_NO_SCRATCH;
    /* Keep everything below fixed/root/scratch windows reserved. Project
     * only unambiguous conventional ranges above those allocations. */
    uint32_t low=out->scratch+out->scratch_size;
    if(!emit(out,0,low,2))return ATV_PLAN_MAP_FULL;
    cursor=low;uint32_t total=0;
    while(cursor<ATV_RAM_LIMIT){
        uint32_t next=ATV_RAM_LIMIT;unsigned covers=0,available=0;
        for(unsigned i=0;i<n;++i){
            if(spans[i].lo>cursor&&spans[i].lo<next)next=spans[i].lo;
            if(spans[i].hi>cursor&&spans[i].hi<next)next=spans[i].hi;
            if(spans[i].lo<=cursor&&cursor<spans[i].hi){++covers;available+=spans[i].free;}
        }
        int free=covers==1&&available==1;
        if(!emit(out,cursor,next,free?1:2))return ATV_PLAN_MAP_FULL;
        if(free)total+=next-cursor;
        cursor=next;
    }
    return total>=16*1024*1024?ATV_PLAN_OK:ATV_PLAN_NO_SCRATCH;
}
