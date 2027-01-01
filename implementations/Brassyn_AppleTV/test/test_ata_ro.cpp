// SPDX-License-Identifier: GPL-3.0-only
#include "ata_ro.hpp"
#include <cassert>
#include <cstdio>
using namespace hbboot::ata_ro;
static uint16_t identify_words[256];
static unsigned n=0, commands=0;
static uint8_t command=0, count=0, high=0, low=0;
static bool fault=false;
static uint8_t in8(uint16_t p){
    assert((p>=0x2058&&p<=0x205f)||p==0x2066);
    if(p==0x205f||p==0x2066)return fault?0xff:command&&n<256?0x48:0x40;
    return 0;
}
static uint16_t in16(uint16_t p){
    assert(p==0x2058&&n<256);
    unsigned i=n++;
    return command==0xec?identify_words[i]:uint16_t(i^0x1234);
}
static void out8(uint16_t p,uint8_t v){
    assert(p!=0x2058); // no data output
    if(p==0x2066){assert(v==2);return;}
    assert(p>=0x205a&&p<=0x205f);
    if(p==0x205a)count=v;
    if(p==0x205b){high=low;low=v;}
    if(p==0x205f){assert(v==0xec||v==0x24);if(v==0x24)assert(count==1&&high==0&&low==2);command=v;n=0;++commands;}
}
int main(){
    Channel c;
    assert(native_primary(0x27df8086,0x01018f02,5,0x2059,0x2065,c));
    assert(c.task==0x2058&&c.control==0x2066);
    assert(!native_primary(0x70108086,0x01018000,5,0x2059,0x2065,c));
    assert(!native_primary(0x27df8086,0x01018e02,5,0x2059,0x2065,c));
    assert(!native_primary(0x27df8086,0x01018f02,0,0x2059,0x2065,c));
    assert(!native_primary(0x27df8086,0x01018f02,5,0x1f1,0x3f5,c));
    assert(native_primary(0x27df8086,0x01018f02,5,0x2059,0x2065,c));
    identify_words[49]=0x200;identify_words[83]=0x4400;identify_words[100]=32768;
    Reader r({in8,in16,out8},c);uint16_t w[256];uint8_t b[512];
    assert(r.identify(w)&&r.capacity()==32768);
    assert(!r.read(32768,b)&&commands==1);
    assert(r.read(2,b)&&commands==2);
    assert(b[0]==0x34&&b[1]==0x12);
    fault=true;assert(!r.read(2,b)&&commands==2);
    fault=false;assert(!r.read(2,b)&&commands==2);
    puts("PASS native PCI gate, IDENTIFY, LBA48 read, bounds and sticky failure; only read commands");
}
