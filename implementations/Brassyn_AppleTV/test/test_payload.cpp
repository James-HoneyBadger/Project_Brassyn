// SPDX-License-Identifier: GPL-3.0-only
#include "payload.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hbboot;
struct Disk{std::vector<uint8_t> bytes;unsigned reads{};};
bool read(void* ctx,uint32_t lba,uint8_t (&out)[512]){
    auto& d=*static_cast<Disk*>(ctx);++d.reads;
    if(lba>=d.bytes.size()/512)return false;
    memcpy(out,d.bytes.data()+size_t(lba)*512,512);return true;
}
int main(int argc,char** argv){
    if(argc==4){
        FILE* f=fopen(argv[1],"rb");assert(f);
        assert(fseek(f,0,SEEK_END)==0);long length=ftell(f);rewind(f);
        assert(length>0&&!(length%512));Disk d;d.bytes.resize(length);
        assert(fread(d.bytes.data(),1,length,f)==size_t(length));fclose(f);
        uint8_t header[512];assert(read(&d,0,header));
        payload::Catalog catalog;
        bool ok=payload::catalog(header,unsigned(length/512),catalog);
        if(!strcmp(argv[2],"catalog-bad")){assert(!ok);return 0;}
        assert(ok);
        unsigned target=unsigned(argv[3][0]-'0');assert(target<4);
        auto& r=catalog.targets[target];
        if(!strcmp(argv[2],"absent")){assert(!r.present);return 0;}
        assert(r.present);
        std::vector<uint8_t> a(r.image.bytes),b(r.archive.bytes);
        ok=payload::stage(read,&d,r.image,a.data(),a.size())&&
           (!r.archive.bytes||payload::stage(read,&d,r.archive,b.data(),b.size()));
        if(!strcmp(argv[2],"digest-bad")){assert(!ok);return 0;}
        assert(ok);
        bool matches=payload::candidate(target,r,a.data(),b.data());
        assert(matches==(!strcmp(argv[2],"valid")));
        // Capacity refusal must issue no reads.
        auto before=d.reads;assert(!payload::stage(read,&d,r.image,a.data(),a.size()-1)&&before==d.reads);
        printf("PASS: full target %u %s, %u reads\n",target,argv[2],d.reads);
        return 0;
    }
    uint8_t digest[32];
    const uint8_t abc[]={97,98,99};
    const uint8_t expected[32]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,
        0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
    payload::sha256(abc,sizeof abc,digest);assert(payload::equal(digest,expected,32));
    puts("PASS: SHA-256 known vector");
}
