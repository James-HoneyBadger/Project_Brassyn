// SPDX-License-Identifier: GPL-3.0-only
#include "adapters.hpp"
namespace hbboot::adapters {
namespace {
uint32_t le32(const uint8_t* p) {
    return uint32_t(p[0]) | uint32_t(p[1])<<8 | uint32_t(p[2])<<16 | uint32_t(p[3])<<24;
}
bool same(const uint8_t* p,const char* s,unsigned n) {
    for(unsigned i=0;i<n;++i) if(p[i]!=uint8_t(s[i])) return false;
    return true;
}
struct Extent { uint32_t lba,bytes,crc; };
struct Record { uint32_t id;Extent image,aux; };
uint32_t block_count(uint32_t n) { return n/512+(n%512!=0); }
bool valid(const Extent& e,uint32_t sectors,uint32_t max) {
    return e.lba && e.lba<sectors && e.bytes && e.bytes<=max &&
           block_count(e.bytes)<=sectors-e.lba;
}
bool empty(const Extent& e) { return !e.lba&&!e.bytes&&!e.crc; }
bool overlaps(const Extent& a,const Extent& b) {
    return a.lba<b.lba+block_count(b.bytes) && b.lba<a.lba+block_count(a.bytes);
}
Extent decode(const uint8_t* p) { return {le32(p),le32(p+4),le32(p+8)}; }
// Strict envelope for the HBU static i386 Mach-O packer. This need not be
// the NTATV layout. No entry address is executed by the inspection stage.
bool native_macho(const uint8_t* p,uint32_t bytes) {
    if(bytes<8192 || (bytes&4095) || le32(p)!=0xfeedface ||
       le32(p+4)!=7 || le32(p+8)!=3 || le32(p+12)!=2 ||
       le32(p+16)!=3 || le32(p+20)!=328 || le32(p+24)!=1) return false;
    const uint8_t* t=p+28;const uint8_t* d=t+124;const uint8_t* th=d+124;
    uint32_t text_size=le32(t+28),data_size=le32(d+28);
    if(le32(t)!=1 || le32(t+4)!=124 || !same(t+8,"__TEXT",6) ||
       le32(t+24)!=0x100000 || text_size<8192 || (text_size&4095) ||
       text_size>=bytes || le32(t+32)!=0 || le32(t+36)!=text_size ||
       le32(t+40)!=5 || le32(t+44)!=5 || le32(t+48)!=1 || le32(t+52) ||
       le32(d)!=1 || le32(d+4)!=124 || !same(d+8,"__DATA",6) ||
       le32(d+24)!=0x100000+text_size || !data_size || (data_size&4095) ||
       data_size!=bytes-text_size || le32(d+32)!=text_size || le32(d+36)!=data_size ||
       le32(d+40)!=3 || le32(d+44)!=3 || le32(d+48)!=1 || le32(d+52) ||
       le32(th)!=5 || le32(th+4)!=80 || le32(th+8)!=1 ||
       le32(th+12)!=16 || le32(th+56)!=0x101000) return false;
    // One file-backed section within each segment.
    return le32(t+88)==0x101000 && le32(t+92)>0 &&
           le32(t+92)<=text_size-4096 && le32(t+96)==4096 &&
           le32(d+88)==0x100000+text_size && le32(d+92)>0 &&
           le32(d+92)<=data_size && le32(d+96)==text_size;
}
bool ntatv_candidate(const uint8_t* p,uint32_t bytes) {
    // Only classify an i386 Mach-O executable with bounded load commands.
    // NTATV ABI, disk mapping and entry requirements remain unverified.
    uint32_t count=le32(p+16),size=le32(p+20);
    if(bytes<512 || le32(p)!=0xfeedface || le32(p+4)!=7 ||
       le32(p+12)!=2 || !count || count>32 || size>484 || size>bytes-28) return false;
    unsigned pos=28;bool segment=false,thread=false;
    for(uint32_t i=0;i<count;++i) {
        if(pos>28+size || 28+size-pos<8) return false;
        uint32_t cmd=le32(p+pos),len=le32(p+pos+4);
        if(len<8 || (len&3) || len>28+size-pos) return false;
        if(cmd==1) {
            if(len<56) return false;
            uint32_t offset=le32(p+pos+32),length=le32(p+pos+36);
            if(offset>bytes || length>bytes-offset || length>le32(p+pos+28)) return false;
            segment=true;
        }
        if(cmd==5 && len==80 && le32(p+pos+8)==1 && le32(p+pos+12)==16) thread=true;
        pos+=len;
    }
    return pos==28+size && segment && thread;
}
}
bool native_header(const uint8_t* image,uint32_t bytes) {return image && native_macho(image,bytes);}
bool ntatv_header(const uint8_t* image,uint32_t bytes) {return image && bytes>=512 && ntatv_candidate(image,bytes);}
bool ntatv_layout(const uint8_t* p,uint32_t bytes,NTLayout& out){
    out={};
    // Only the observed NTATV 1.1 i386, single mapped PE segment contract.
    if(!p||bytes<8192||le32(p)!=0xfeedface||le32(p+4)!=7||
       le32(p+8)!=3||le32(p+12)!=2||le32(p+16)!=2||
       le32(p+20)!=136||le32(p+24)!=1)return false;
    const auto* seg=p+28;const auto* th=seg+56;
    uint32_t vm=le32(seg+24),mem=le32(seg+28),off=le32(seg+32),file=le32(seg+36);
    uint32_t entry=le32(th+56);
    if(le32(seg)!=1||le32(seg+4)!=56||!same(seg+8,"__PE_FILE__\0\0\0\0\0",16)||
       vm!=0x110000||!file||mem<file||mem>0x200000||off!=4096||
       off>bytes||file!=bytes-off||file<512||
       le32(seg+40)!=7||le32(seg+44)!=5||le32(seg+48)||le32(seg+52)||
       le32(th)!=5||le32(th+4)!=80||le32(th+8)!=1||le32(th+12)!=16||
       entry<vm||entry-vm>=file)return false;
    for(unsigned n=16;n<80;n+=4)if(n!=56&&le32(th+n))return false;
    const auto* pe=p+off;uint32_t ph=le32(pe+60);
    if(!same(pe,"MZ",2)||ph>file-120||!same(pe+ph,"PE\0\0",4)||
       pe[ph+4]!=0x4c||pe[ph+5]!=1||pe[ph+24]!=0x0b||pe[ph+25]!=1||
       le32(pe+ph+40)!=entry-vm||le32(pe+ph+52)!=vm||
       le32(pe+ph+80)>mem)return false;
    out={off,file,vm,mem,entry};return true;
}
uint32_t crc32(const uint8_t* data,unsigned n) {
    uint32_t crc=0xffffffff;
    for(unsigned i=0;i<n;++i) {
        crc^=data[i];
        for(unsigned j=0;j<8;++j) crc=(crc>>1)^((crc&1)?0xedb88320u:0u);
    }
    return ~crc;
}
Inspection inspect(Read read,void* ctx,uint32_t sectors) {
    Inspection result{};
    result.media=Media::rejected;
    uint8_t header[512]{};
    if(!read || sectors<2 || !read(ctx,0,header)) return result;
    if(!same(header,"HBBOOT1\0",8)) {result.media=Media::no_catalog;return result;}
    uint32_t n=le32(header+12),expected=le32(header+16);
    for(unsigned i=16;i<20;++i) header[i]=0;
    if(le32(header+8)!=1 || !n || n>4 || crc32(header,512)!=expected) return result;
    Record records[4]{};
    Extent ranges[8]{};
    unsigned nr=0,seen=0;
    for(unsigned i=0;i<n;++i) {
        const uint8_t* p=header+32+i*32;
        Record r{le32(p),decode(p+4),decode(p+16)};
        if(r.id<1 || r.id>4 || (seen&(1u<<r.id)) || le32(p+28)) return result;
        seen|=1u<<r.id;
        if(!valid(r.image,sectors,r.id==1?4u*1024*1024:16u*1024*1024)) return result;
        ranges[nr++]=r.image;
        if(r.id==1) {
            if(!valid(r.aux,sectors,12u*1024*1024) || r.aux.bytes<12) return result;
            ranges[nr++]=r.aux;
        } else if(!empty(r.aux)) return result;
        records[i]=r;
    }
    for(unsigned i=20;i<32;++i) if(header[i]) return result;
    for(unsigned i=32+n*32;i<512;++i) if(header[i]) return result;
    for(unsigned i=0;i<nr;++i) for(unsigned j=0;j<i;++j)
        if(overlaps(ranges[i],ranges[j])) return result;
    result.media=Media::catalog;
    uint8_t data[512]{};
    for(unsigned i=0;i<n;++i) {
        const Record& r=records[i];
        Result state=Result::invalid;
        if(!read(ctx,r.image.lba,data)) {result={};result.media=Media::rejected;return result;}
        if(crc32(data,512)==r.image.crc) {
            if(r.id==1) {
                bool guard=r.image.bytes>=10 && (same(data,"\xeb\x08MVATV1G1",10)||same(data,"\xeb\x08MVATV1G2",10));
                if(!read(ctx,r.aux.lba,data)) {result={};result.media=Media::rejected;return result;}
                if(guard && crc32(data,512)==r.aux.crc && same(data,"MVAR",4) &&
                   le32(data+4)>=1 && le32(data+4)<=4096) state=Result::headers_ok;
            } else if(r.id==2 && native_macho(data,r.image.bytes)) state=Result::headers_ok;
            else if(r.id==3 && native_macho(data,r.image.bytes)) state=Result::abi_pending;
            else if(r.id==4 && ntatv_candidate(data,r.image.bytes)) state=Result::abi_pending;
        }
        result.targets[r.id-1]=state;
    }
    return result;
}
}
