// SPDX-License-Identifier: GPL-3.0-only
#include "bootargs.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define S 48
static void put(uint8_t *p,uint64_t v,unsigned n){
    for(unsigned i=0;i<n;++i)p[i]=(uint8_t)(v>>(8*i));
}
static void desc(uint8_t *p,uint32_t type,uint64_t start,uint64_t pages,uint64_t attr){
    memset(p,0,S);put(p,type,4);put(p+8,start,8);put(p+24,pages,8);put(p+32,attr,8);
}
static enum atv_dma_result run(struct atv_boot_info info,const uint8_t *map){
    return atv_dma_check_map(&info,0xf001000,0x120000,0x110000,0x10000,map,info.map_bytes);
}
int main(void){
    uint8_t map[6*S];
    struct atv_boot_info info={0};
    info.map_addr=0xf002000;info.map_bytes=3*S;info.map_version=1;info.map_stride=S;
    info.kernel_addr=0x100000;info.kernel_bytes=0x20000;
    desc(map,0,0,0x100,0);
    desc(map+S,2,0x100000,0x20,0);
    desc(map+2*S,7,0x120000,0x100,0);
    assert(run(info,map)==ATV_DMA_OK);
    struct atv_boot_info bad=info;bad.map_version=0;
    assert(run(bad,map)==ATV_DMA_MAP_METADATA);
    bad=info;bad.kernel_addr=0x101000;
    assert(run(bad,map)==ATV_DMA_KERNEL_BASE);
    bad=info;bad.kernel_bytes=0x1ffff;
    assert(run(bad,map)==ATV_DMA_IMAGE_EXTENT);
    bad=info;bad.tree_addr=0x110000;bad.tree_bytes=4096;
    assert(run(bad,map)==ATV_DMA_TREE_OVERLAP);
    bad=info;bad.map_addr=0x110000;
    assert(run(bad,map)==ATV_DMA_MAP_OVERLAP);
    desc(map+S,7,0x100000,0x20,0);
    assert(run(info,map)==ATV_DMA_MAP_TYPE);
    desc(map+S,2,0x100000,0x20,UINT64_C(1)<<63);
    assert(run(info,map)==ATV_DMA_MAP_RUNTIME);
    desc(map+S,2,0x100000,0x1f,0);
    assert(run(info,map)==ATV_DMA_MAP_HOLE);
    desc(map+S,2,0x100000,0x21,0);
    assert(run(info,map)==ATV_DMA_OK); /* overlap exclusively beyond image */
    desc(map+2*S,7,0x11f000,0x100,0);
    assert(run(info,map)==ATV_DMA_MAP_OVERLAP_DESC);
    desc(map+2*S,7,0x120000,0x100,0);
    desc(map+S,2,0x100001,0x20,0);
    assert(run(info,map)==ATV_DMA_DESCRIPTOR);
    /* Physical Apple TV diagnostic: firmware allocation extends past
     * the linked image into boot args, map, tree and runtime descriptors. */
    info.kernel_bytes=0xab000;info.map_bytes=sizeof map;
    info.map_addr=0x122000;info.tree_addr=0x120000;info.tree_bytes=0x1414;
    info.system_table=0x173f10;
    desc(map,0,0,0x100,0);
    desc(map+S,2,0x100000,0x23,0xf);
    desc(map+2*S,7,0x123000,0xb8c4,0xf);
    desc(map+3*S,5,0x123000,0x25,UINT64_C(0x800000000000000f));
    desc(map+4*S,6,0x148000,0x2b,UINT64_C(0x800000000000000f));
    desc(map+5*S,6,0x173000,1,UINT64_C(0x800000000000000f));
    assert(atv_dma_check_map(&info,0x119000,0x119000,0x10c000,0x8000,map,sizeof map)==ATV_DMA_OK);
    assert(atv_dma_check_map(&info,0x119000,0x119000,0x115000,0x3000,map,sizeof map)==ATV_DMA_OK);
    assert(atv_dma_check_map(&info,0x118000,0x119000,0x115000,0x3000,map,sizeof map)==ATV_DMA_ARGS_OVERLAP);
    assert(atv_dma_check_map(&info,0x119000,0x119000,0x118000,0x2000,map,sizeof map)==ATV_DMA_POOL_RANGE);
    desc(map+S,7,0x100000,0x23,0xf);
    assert(atv_dma_check_map(&info,0x119000,0x119000,0x115000,0x3000,map,sizeof map)==ATV_DMA_MAP_TYPE);
    desc(map+S,2,0x100000,0x23,0xf);
    desc(map+3*S,5,0x118000,1,UINT64_C(0x800000000000000f));
    assert(atv_dma_check_map(&info,0x119000,0x119000,0x115000,0x3000,map,sizeof map)==ATV_DMA_MAP_OVERLAP_DESC);
    desc(map+3*S,5,0x123001,1,UINT64_C(0x800000000000000f));
    assert(atv_dma_check_map(&info,0x119000,0x119000,0x115000,0x3000,map,sizeof map)==ATV_DMA_DESCRIPTOR);
    puts("PASS: DMA ownership and real Apple EFI runtime overlays");
}
