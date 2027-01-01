// SPDX-License-Identifier: GPL-3.0-only
#include "payload.hpp"
namespace hbboot::payload {
namespace {
uint32_t le(const uint8_t* p) {
    return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;
}
uint32_t be(const uint8_t* p) {
    return uint32_t(p[3])|uint32_t(p[2])<<8|uint32_t(p[1])<<16|uint32_t(p[0])<<24;
}
uint32_t ror(uint32_t x,unsigned n) {return (x>>n)|(x<<(32-n));}
constexpr uint32_t k[64]={
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};
void compress(uint32_t (&h)[8],const uint8_t* p) {
    uint32_t w[64];
    for(unsigned i=0;i<16;++i) w[i]=be(p+4*i);
    for(unsigned i=16;i<64;++i) {
        uint32_t a=w[i-15],b=w[i-2];
        w[i]=(ror(a,7)^ror(a,18)^(a>>3))+w[i-16]+(ror(b,17)^ror(b,19)^(b>>10))+w[i-7];
    }
    uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],z=h[7];
    for(unsigned i=0;i<64;++i) {
        uint32_t t=z+(ror(e,6)^ror(e,11)^ror(e,25))+((e&f)^(~e&g))+k[i]+w[i];
        uint32_t u=(ror(a,2)^ror(a,13)^ror(a,22))+((a&b)^(a&c)^(b&c));
        z=g;g=f;f=e;e=d+t;d=c;c=b;b=a;a=t+u;
    }
    h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=z;
}
uint32_t blocks(uint32_t n){return n/512+(n%512!=0);}
bool extent(const uint8_t* p,uint32_t sectors,uint32_t max,Extent& e) {
    e.lba=le(p);e.bytes=le(p+4);
    for(unsigned i=0;i<32;++i)e.sha[i]=p[8+i];
    return e.lba>0 && e.lba<sectors && e.bytes>0 && e.bytes<=max && blocks(e.bytes)<=sectors-e.lba;
}
bool zero(const uint8_t* p,unsigned n){for(unsigned i=0;i<n;++i)if(p[i])return false;return true;}
uint32_t crc32c(const uint8_t* p,uint32_t n){
    uint32_t table[256];
    for(unsigned i=0;i<256;++i){uint32_t v=i;for(unsigned j=0;j<8;++j)v=(v>>1)^((v&1)?0x82f63b78u:0);table[i]=v;}
    uint32_t crc=0xffffffffu;
    while(n--)crc=(crc>>8)^table[(crc^*p++)&255];
    return ~crc;
}
}
bool equal(const uint8_t* a,const uint8_t* b,uint32_t n){
    uint8_t diff=0;while(n--)diff|=*a++^*b++;return diff==0;
}
void sha256(const uint8_t* data,uint32_t bytes,uint8_t (&out)[32]){
    uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    uint32_t n=bytes;
    while(n>=64){compress(h,data);data+=64;n-=64;}
    uint8_t last[64]{};
    for(unsigned i=0;i<n;++i)last[i]=data[i];
    last[n]=0x80;
    if(n>=56){compress(h,last);for(auto& v:last)v=0;}
    uint64_t bits=uint64_t(bytes)*8;
    for(unsigned i=0;i<8;++i)last[63-i]=uint8_t(bits>>(8*i));
    compress(h,last);
    for(unsigned i=0;i<8;++i)for(unsigned j=0;j<4;++j)out[i*4+j]=uint8_t(h[i]>>(24-8*j));
}
bool catalog(const uint8_t (&raw)[512],uint32_t sectors,Catalog& out){
    out={};
    if(sectors<2 || !equal(raw,reinterpret_cast<const uint8_t*>("HBBOOT2\0"),8) || le(raw+8)!=2)return false;
    uint32_t n=le(raw+12);
    if(!n || n>4 || !zero(raw+20,12) || !zero(raw+32+n*88,512-32-n*88))return false;
    uint8_t copy[512];
    for(unsigned i=0;i<512;++i)copy[i]=raw[i];
    for(unsigned i=16;i<20;++i)copy[i]=0;
    if(adapters::crc32(copy,512)!=le(raw+16))return false;
    Catalog result{};
    Extent spans[8]{};unsigned count=0;
    for(unsigned i=0;i<n;++i){
        const uint8_t* p=raw+32+i*88;uint32_t id=le(p);
        if(!id || id>4 || result.targets[id-1].present || le(p+84))return false;
        auto& r=result.targets[id-1];
        if(!extent(p+4,sectors,id==1?4u*1024*1024:16u*1024*1024,r.image))return false;
        spans[count++]=r.image;
        if(id==1){
            if(!extent(p+44,sectors,12u*1024*1024,r.archive)||r.archive.bytes<12)return false;
            spans[count++]=r.archive;
        }else if(!zero(p+44,40))return false;
        r.present=true;
    }
    for(unsigned i=0;i<count;++i)for(unsigned j=0;j<i;++j)
        if(spans[i].lba<spans[j].lba+blocks(spans[j].bytes) &&
           spans[j].lba<spans[i].lba+blocks(spans[i].bytes))return false;
    sha256(raw,512,result.digest);out=result;return true;
}
bool stage(adapters::Read read,void* context,const Extent& e,uint8_t* dst,uint32_t capacity,ReadBlocks burst){
    if(!read || !dst || !e.bytes || e.bytes>capacity || !e.lba ||
       blocks(e.bytes)>0xffffffffu-e.lba)return false;
    uint8_t sector[512];
    uint32_t left=e.bytes,lba=e.lba,offset=0;
    while(left){
        if(burst&&left>=512){
            unsigned count=left/512;if(count>32)count=32;
            unsigned bytes=count*512;
            if(!burst(context,lba,count,dst+offset,capacity-offset))return false;
            lba+=count;offset+=bytes;left-=bytes;continue;
        }
        if(!read(context,lba++,sector))return false;
        unsigned n=left>512?512:left;
        for(unsigned i=0;i<n;++i)dst[offset+i]=sector[i];
        offset+=n;left-=n;
    }
    uint8_t digest[32];sha256(dst,e.bytes,digest);
    return equal(digest,e.sha,32);
}
bool archive_matches(const uint8_t* kernel,uint32_t ks,const uint8_t* archive,uint32_t as){
    if(!kernel||!archive||ks<10||ks>4u*1024*1024||as<12||as>12u*1024*1024||
       (!equal(kernel,reinterpret_cast<const uint8_t*>("\xeb\x08MVATV1G1"),10)&&
        !equal(kernel,reinterpret_cast<const uint8_t*>("\xeb\x08MVATV1G2"),10)&&
        !equal(kernel,reinterpret_cast<const uint8_t*>("\xeb\x08MVATV1G3"),10))||
       !equal(archive,reinterpret_cast<const uint8_t*>("MVAR"),4))return false;
    uint32_t count=le(archive+4),pos=12,manifest_end=12,embedded=0;
    if(!count||count>4096||crc32c(archive+12,as-12)!=le(archive+8))return false;
    // Two passes: establish exact manifest end, then check every file range.
    for(unsigned pass=0;pass<2;++pass){
        pos=12;
        for(uint32_t i=0;i<count;++i){
            if(pos>as||as-pos<16)return false;
            const uint8_t* p=archive+pos;unsigned pn=p[0],nn=p[1],kind=p[2];
            uint32_t size=le(p+4),off=le(p+12);pos+=16;
            if(!pn||!nn||kind>1||p[3]||le(p+8)||pn+nn+2>as-pos||
               archive[pos+pn]||archive[pos+pn+nn+1])return false;
            for(unsigned j=0;j<pn;++j)if(!archive[pos+j])return false;
            for(unsigned j=0;j<nn;++j)if(!archive[pos+pn+1+j])return false;
            if(kind==0){if(size||off)return false;}
            else if(off>as||size>as-off)return false;
            if(pass&&kind==1){
                if(off<manifest_end)return false;
                if(pn==5&&nn==10&&equal(archive+pos,reinterpret_cast<const uint8_t*>("/boot"),5)&&
                   equal(archive+pos+pn+1,reinterpret_cast<const uint8_t*>("kernel.bin"),10)){
                    if(++embedded!=1||size!=ks||!equal(archive+off,kernel,ks))return false;
                }
            }
            pos+=pn+nn+2;
        }
        manifest_end=pos;
    }
    return embedded==1;
}
bool candidate(unsigned target,const Record& r,const uint8_t* image,const uint8_t* archive){
    if(!r.present||!image)return false;
    if(target==0)return archive_matches(image,r.image.bytes,archive,r.archive.bytes);
    if(target==1)return adapters::native_header(image,r.image.bytes);
    if(target==2)return adapters::native_header(image,r.image.bytes)&&
        equal(image+4096,reinterpret_cast<const uint8_t*>("\xeb\x08HBBATV1G"),10);
    if(target==3){adapters::NTLayout layout;return adapters::ntatv_layout(image,r.image.bytes,layout); }
    return false;
}
}
