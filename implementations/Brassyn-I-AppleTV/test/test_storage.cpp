// SPDX-License-Identifier: GPL-3.0-only
#include "storage.hpp"
#include "adapters.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hbboot;
struct Mock {
    unsigned calls{},in_toggle{},out_toggle{},position{},length{},commands{};
    uint32_t tag{},lba{};
    bool bad_tag{},wrong_sector{},failed{},short_burst{};
    static int transfer(void* context,bool in,unsigned ep,unsigned toggle,uint8_t* p,unsigned n) {
        auto& m=*static_cast<Mock*>(context);
        ++m.calls;
        if(!in) {
            assert(ep==2 && toggle==m.out_toggle && n==31);
            assert(!memcmp(p,"USBC",4) && p[12]==0x80 && !p[13] && p[14]==10);
            assert(p[15]==0x25 || p[15]==0x28);
            m.out_toggle^=1;m.position=0;++m.commands;
            m.tag=p[4]|unsigned(p[5])<<8;
            m.length=p[15]==0x25?8:512u*p[23];
            m.lba=0;
            if(p[15]==0x28) {
                assert(p[23]>=1 && p[23]<=32 && !p[22]);
                assert((unsigned(p[8])|(unsigned(p[9])<<8))==m.length);
                m.lba=uint32_t(p[17])<<24|uint32_t(p[18])<<16|uint32_t(p[19])<<8|p[20];
            }
            return n;
        }
        assert(ep==1 && toggle==m.in_toggle);
        m.in_toggle^=1;
        memset(p,0,n);
        if(m.position<m.length) {
            if(m.length==8) {assert(n==8);p[3]=7;p[6]=m.wrong_sector?4:2;}
            else {assert(n==64);memset(p,0xab,n);}
            m.position+=n;
        } else {
            assert(n==13);
            memcpy(p,"USBS",4);p[4]=uint8_t(m.tag+(m.bad_tag?1:0));p[5]=uint8_t(m.tag>>8);
            p[12]=m.failed?1:0;
        }
        return n;
    }
    static int burst(void* context,unsigned ep,unsigned toggle,uint8_t* p,unsigned n){
        auto& m=*static_cast<Mock*>(context);++m.calls;
        assert(ep==1&&toggle==m.in_toggle&&n==m.length&&m.position==0);
        memset(p,0xab,n);m.position=n;m.in_toggle^=(n/64)&1u;
        return m.short_burst?int(n)-64:int(n);
    }
};
struct Disk { std::vector<uint8_t> bytes;unsigned reads{};bool fail{}; };
bool read(void* context,uint32_t lba,uint8_t (&sector)[512]) {
    auto& d=*static_cast<Disk*>(context);
    ++d.reads;
    if(d.fail || lba>=d.bytes.size()/512) return false;
    memcpy(sector,d.bytes.data()+512*lba,512); return true;
}
int main(int argc,char** argv) {
    if(argc==3) {
        FILE* f=fopen(argv[1],"rb");assert(f);
        assert(fseek(f,0,SEEK_END)==0);long length=ftell(f);assert(length>0 && !(length%512));
        rewind(f);
        Disk d;d.bytes.resize(length);
        assert(fread(d.bytes.data(),1,length,f)==size_t(length));fclose(f);
        auto result=adapters::inspect(read,&d,unsigned(length/512));
        using adapters::Result;
        using adapters::Media;
        if(!strcmp(argv[2],"valid")) {
            assert(result.media==Media::catalog && d.reads==6);
            assert(result.targets[0]==Result::headers_ok && result.targets[1]==Result::headers_ok);
            assert(result.targets[2]==Result::abi_pending && result.targets[3]==Result::abi_pending);
        } else if(!strcmp(argv[2],"payload-bad") || !strcmp(argv[2],"macho-bad")) {
            assert(result.media==Media::catalog && result.targets[1]==Result::invalid && d.reads==6);
        } else if(!strcmp(argv[2],"guard-bad")) {
            assert(result.media==Media::catalog && result.targets[0]==Result::invalid && d.reads==6);
        } else if(!strcmp(argv[2],"foreign")) {
            assert(result.media==Media::no_catalog && d.reads==1);
        } else assert(result.media==Media::rejected && d.reads==1);
        printf("PASS: catalog %s, %u bounded sector reads\n",argv[2],d.reads);
        return 0;
    }
    uint8_t descriptor[]={9,2,32,0,1,1,0,0x80,50,9,4,0,0,2,8,6,0x50,0,
                          7,5,0x81,2,64,0,0,7,5,2,2,64,0,0};
    storage::Endpoint ep;
    assert(storage::select(descriptor,sizeof descriptor,ep));
    for(unsigned i=0;i<sizeof descriptor;++i) assert(!storage::select(descriptor,i,ep));
    descriptor[16]=0x62;assert(!storage::select(descriptor,sizeof descriptor,ep));descriptor[16]=0x50;
    assert(storage::select(descriptor,sizeof descriptor,ep));
    Mock m;storage::Reader r(ep,Mock::transfer,&m);
    assert(r.open() && r.sectors()==8);
    uint8_t block[512];
    unsigned calls=m.calls;
    assert(!r.read(8,block) && m.calls==calls);
    assert(r.read(7,block) && m.lba==7 && block[511]==0xab && m.commands==2);
    m.bad_tag=true;assert(!r.read(0,block) && !r.sectors());
    calls=m.calls;assert(!r.read(0,block) && m.calls==calls);
    Mock m2;m2.wrong_sector=true;storage::Reader r2(ep,Mock::transfer,&m2);assert(!r2.open());
    Mock m3;m3.failed=true;storage::Reader r3(ep,Mock::transfer,&m3);assert(!r3.open());
    Mock mb;storage::Reader rb(ep,Mock::transfer,&mb,Mock::burst);
    assert(rb.open()&&rb.sectors()==8);
    uint8_t batch[8*512];
    calls=mb.calls;
    assert(!rb.read_blocks(0,0,batch,sizeof batch)&&!rb.read_blocks(7,2,batch,sizeof batch)&&
           !rb.read_blocks(0,33,batch,sizeof batch)&&!rb.read_blocks(0,3,batch,1535)&&mb.calls==calls);
    assert(rb.read_blocks(0,8,batch,sizeof batch)&&mb.calls==calls+3&&batch[4095]==0xab);
    mb.short_burst=true;assert(!rb.read_blocks(0,2,batch,sizeof batch)&&!rb.sectors());
    calls=mb.calls;assert(!rb.read_blocks(0,1,batch,sizeof batch)&&mb.calls==calls);
    assert(adapters::crc32(reinterpret_cast<const uint8_t*>("123456789"),9)==0xcbf43926);
    Disk d;d.bytes.resize(1024);d.fail=true;
    assert(adapters::inspect(read,&d,2).media==adapters::Media::rejected && d.reads==1);
    puts("PASS: read-only BOT capacity/read10, packet toggles, bounds, CSW rejection and descriptor validation");
}
