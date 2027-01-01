// SPDX-License-Identifier: GPL-3.0-only
#include "gpt_scan.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace hbboot::partition;
struct Disk {uint8_t data[128][512]{};unsigned visits{};};
static void put(uint8_t* p,uint32_t v){for(unsigned i=0;i<4;++i)p[i]=uint8_t(v>>(8*i));}
static bool read(void* c,uint32_t lba,uint8_t* b){auto& d=*static_cast<Disk*>(c);if(lba>=128)return false;memcpy(b,d.data[lba],512);return true;}
static void visit(void* c,const Entry& e){auto& d=*static_cast<Disk*>(c);assert(e.first==40+d.visits*10&&e.last==e.first+9);++d.visits;}
static void build(Disk& d,bool overlap=false){
    memset(d.data,0,sizeof d.data);
    auto* t=d.data[2];
    for(unsigned i=0;i<2;++i){auto* e=t+128*i;e[0]=1;e[16]=i+1;put(e+32,i&&overlap?45:40+i*10);put(e+40,49+i*10);e[56]='X';}
    memcpy(d.data[95],d.data[2],32*512);
    uint32_t crc=~crc_step(0xffffffff,t,32*512);
    for(unsigned i=0;i<2;++i){auto* h=d.data[i?127:1];memcpy(h,"EFI PART",8);put(h+8,65536);put(h+12,92);put(h+24,i?127:1);put(h+32,i?1:127);put(h+40,34);put(h+48,94);h[56]=1;put(h+72,i?95:2);put(h+80,128);put(h+84,128);put(h+88,crc);put(h+16,~crc_step(0xffffffff,h,92));}
    d.visits=0;
}
int main(){
    Disk d;build(d);assert(scan(read,&d,128,visit,&d)&&d.visits==2);
    build(d);d.data[95][8]^=1;assert(!scan(read,&d,128,visit,&d)&&!d.visits);
    build(d,true);assert(!scan(read,&d,128,visit,&d)&&!d.visits);
    build(d);d.data[1][16]^=1;assert(!scan(read,&d,128,visit,&d)&&!d.visits);
    puts("PASS GPT duplicate types, both CRCs, overlap rejection, no partial exposure");
}
