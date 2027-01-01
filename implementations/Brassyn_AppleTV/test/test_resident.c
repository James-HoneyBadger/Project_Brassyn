/* SPDX-License-Identifier: GPL-3.0-only */
#include "resident.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define S 48
static void put(uint8_t*p,uint64_t v,unsigned n){for(unsigned i=0;i<n;++i)p[i]=(uint8_t)(v>>(8*i));}
static void desc(uint8_t *p,uint32_t type,uint32_t lo,uint32_t hi,uint64_t attr){
    memset(p,0,S);put(p,type,4);put(p+8,lo,8);put(p+24,(hi-lo)/4096,8);put(p+32,attr,8);
}
int main(void){
    uint8_t map[6*S];struct atv_plan plan;struct atv_boot_info b={0};
    b.kernel_addr=0x100000;b.kernel_bytes=0x0f00000;b.map_addr=0x1010000;
    b.map_bytes=sizeof map;b.map_stride=S;b.map_version=1;
    b.tree_addr=0x1020000;b.tree_bytes=4096;b.system_table=0x1030000;
    desc(map,2,0x100000,0x1000000,0);
    desc(map+S,7,0x1000000,0xf000000,0);
    desc(map+2*S,5,0x1010000,0x1031000,UINT64_C(1)<<63);
    desc(map+3*S,0,0x25b0000,0x2601000,0);
    desc(map+4*S,6,0x9000000,0x9100000,UINT64_C(1)<<63);
    desc(map+5*S,0,0xf000000,0x10000000,0);
    assert(atv_plan_resident(&b,0x1000000,0xf00000,map,sizeof map,&plan)==ATV_PLAN_OK);
    assert(plan.root==ATV_G3_ROOT_MIN&&plan.scratch==0x7300000);
    for(unsigned i=0;i<plan.count;++i)if(plan.e820[i].type==1){
        assert(plan.e820[i].start>=0x7310000);
        assert(plan.e820[i].start+plan.e820[i].length<=0x9000000||plan.e820[i].start>=0x9100000);
    }
    desc(map+3*S,6,0x4100000,0x4110000,UINT64_C(1)<<63);
    assert(atv_plan_resident(&b,0x1000000,0xf00000,map,sizeof map,&plan)==ATV_PLAN_FIXED_CONFLICT);
    desc(map+3*S,6,0x6000000,0x6010000,UINT64_C(1)<<63);
    assert(atv_plan_resident(&b,0x1000000,0xf00000,map,sizeof map,&plan)==ATV_PLAN_OK);
    assert(plan.root==0x6010000);
    puts("PASS: resident G3 layout, protected overlays, root relocation, E820 reservation");
}
