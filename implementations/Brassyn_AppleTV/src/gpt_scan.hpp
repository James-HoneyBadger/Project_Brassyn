// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "gpt_slice.hpp"
namespace hbboot::partition {
struct Entry {uint8_t type[16],id[16];uint32_t first,last;char name[37];};
using Visit=void(*)(void*,const Entry&);
// Validate both GPT copies in their entirety before exposing any entries.
// No writes, and no assumption that partition type IDs are unique.
inline bool scan(ReadSector read,void* ctx,uint32_t cap,Visit visit,void* vctx){
    if(!read||!visit||cap<68)return false;
    uint8_t a[512],b[512],t[512],zero[16]={};
    if(!header(read,ctx,cap,false,a)||!header(read,ctx,cap,true,b)||
       !same(a+40,b+40,32)||le32(a+88)!=le32(b+88))return false;
    uint32_t expect=le32(a+88),crc=0xffffffff;
    Entry entries[128];unsigned n=0;
    for(unsigned i=0;i<32;++i){
        if(!read(ctx,2+i,t)||!read(ctx,cap-33+i,b)||!same(t,b,512))return false;
        crc=crc_step(crc,t,512);
        for(unsigned j=0;j<4;++j){
            const uint8_t* e=t+j*128;
            if(same(e,zero,16))continue;
            uint32_t first=le32(e+32),last=le32(e+40);
            if(le32(e+36)||le32(e+44)||first<34||last<first||last>cap-34||same(e+16,zero,16))return false;
            for(unsigned k=0;k<n;++k)if((first<=entries[k].last&&entries[k].first<=last)||same(e+16,entries[k].id,16))return false;
            Entry& out=entries[n++];
            for(unsigned k=0;k<16;++k){out.type[k]=e[k];out.id[k]=e[k+16];}
            out.first=first;out.last=last;
            unsigned k=0;for(;k<36;++k){uint8_t lo=e[56+2*k],hi=e[57+2*k];if(!lo&&!hi)break;out.name[k]=!hi&&lo>=32&&lo<=126?char(lo):'?';}
            out.name[k]=0;
        }
    }
    if(~crc!=expect)return false;
    for(unsigned k=0;k<n;++k)visit(vctx,entries[k]);
    return true;
}
}
