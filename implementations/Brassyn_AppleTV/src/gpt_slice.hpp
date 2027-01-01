// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "partition_io.hpp"
namespace hbboot::partition {
// Narrow GPT reader for installer-created disks. Reject noncanonical table
// geometry, duplicate identifiers, overlaps, and disagreement with backup.
using ReadSector=bool (*)(void*,uint32_t,uint8_t*);
inline uint32_t le32(const uint8_t* p){
    return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;
}
inline bool same(const uint8_t* a,const uint8_t* b,unsigned n){
    while(n--)if(*a++!=*b++)return false;
    return true;
}
inline uint32_t crc_step(uint32_t crc,const uint8_t* p,unsigned n){
    while(n--){crc^=*p++;for(unsigned i=0;i<8;++i)crc=(crc>>1)^((crc&1)?0xedb88320u:0);}
    return crc;
}
inline bool header(ReadSector read,void* ctx,uint32_t cap,bool backup,uint8_t* h){
    uint32_t lba=backup?cap-1:1;
    if(!read(ctx,lba,h)||!same(h,reinterpret_cast<const uint8_t*>("EFI PART"),8)||
       le32(h+8)!=65536||le32(h+12)!=92||le32(h+20)||le32(h+24)!=lba||
       le32(h+32)!=(backup?1:cap-1)||le32(h+40)!=34||le32(h+48)!=cap-34||
       le32(h+72)!=(backup?cap-33:2)||le32(h+80)!=128||le32(h+84)!=128)
        return false;
    for(unsigned i=28;i<=76;i+=8)if((i<56||i==76)&&le32(h+i))return false;
    uint32_t expected=le32(h+16);
    for(unsigned i=16;i<20;++i)h[i]=0;
    return ~crc_step(0xffffffff,h,92)==expected;
}
inline bool find(ReadSector read,void* ctx,uint32_t cap,const uint8_t* type,Slice& out){
    out={};
    if(!read||!type||cap<68)return false;
    uint8_t h[512],b[512],t[512];
    if(!header(read,ctx,cap,false,h)||!header(read,ctx,cap,true,b)||
       !same(h+40,b+40,32)||le32(h+88)!=le32(b+88))return false;
    Slice found{};
    uint32_t crc=0xffffffff,starts[128],ends[128];
    uint8_t ids[128][16];unsigned count=0;
    const uint8_t zero[16]={};
    for(unsigned i=0;i<32;++i){
        if(!read(ctx,2+i,t)||!read(ctx,cap-33+i,b)||!same(t,b,512))return false;
        crc=crc_step(crc,t,512);
        for(unsigned j=0;j<4;++j){
            const uint8_t* e=t+j*128;
            if(same(e,zero,16))continue;
            uint32_t first=le32(e+32),last=le32(e+40);
            if(le32(e+36)||le32(e+44)||first<34||last<first||last>cap-34||
               same(e+16,zero,16))return false;
            for(unsigned k=0;k<count;++k)
                if((first<=ends[k]&&starts[k]<=last)||same(e+16,ids[k],16))return false;
            starts[count]=first;ends[count]=last;
            for(unsigned k=0;k<16;++k)ids[count][k]=e[16+k];
            ++count;
            if(same(e,type,16)){
                if(found.sectors)return false;
                found={first,last-first+1,cap};
            }
        }
    }
    if(~crc!=le32(h+88)||!found.valid())return false;
    out=found;return true;
}
}
