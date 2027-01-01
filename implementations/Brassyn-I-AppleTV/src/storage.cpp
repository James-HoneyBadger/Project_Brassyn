// SPDX-License-Identifier: GPL-3.0-only
#include "storage.hpp"
namespace hbboot::storage {
namespace {
uint32_t le32(const uint8_t* p) {
    return uint32_t(p[0]) | uint32_t(p[1])<<8 | uint32_t(p[2])<<16 | uint32_t(p[3])<<24;
}
uint32_t be32(const uint8_t* p) {
    return uint32_t(p[3]) | uint32_t(p[2])<<8 | uint32_t(p[1])<<16 | uint32_t(p[0])<<24;
}
void setle(uint8_t* p,uint32_t n) {
    for(unsigned i=0;i<4;++i) p[i]=uint8_t(n>>(i*8));
}
}
bool select(const uint8_t* p,size_t n,Endpoint& result) {
    result={};
    if(!p || n<9 || n>512 || p[0]!=9 || p[1]!=2 ||
       unsigned(p[2]|unsigned(p[3])<<8)!=n || p[4]!=1 || !p[5]) return false;
    Endpoint ep{}; bool interface=false;
    for(size_t i=9;i<n;) {
        unsigned len=p[i];
        if(len<2 || len>n-i) return false;
        const uint8_t* d=p+i;
        if(d[1]==4) {
            if(interface || len!=9 || d[2] || d[3] || d[4]!=2 ||
               d[5]!=8 || d[6]!=6 || d[7]!=0x50) return false;
            interface=true;
        } else if(d[1]==5) {
            if(!interface || len!=7 || d[3]!=2 || d[4]!=64 || d[5] ||
               (d[2]&0x70) || !(d[2]&15)) return false;
            uint8_t& endpoint=(d[2]&0x80)?ep.in:ep.out;
            if(endpoint) return false;
            endpoint=d[2]&15;
        } else return false; // no composite/alternate/vendor interface
        i+=len;
    }
    if(!interface || !ep.in || !ep.out) return false;
    ep.config=p[5];result=ep;return true;
}

bool Reader::command(bool capacity,uint32_t lba,unsigned sectors,uint8_t* data) {
    if(!enabled || !packet || !data || !ep.in || !ep.out || ep.in>15 || ep.out>15) return false;
    if(!capacity&&(!sectors||sectors>max_burst_sectors))return false;
    const unsigned bytes=capacity?8:sector_size*sectors;
    uint8_t cbw[31]{};
    uint32_t current=++tag;
    setle(cbw,0x43425355);setle(cbw+4,current);setle(cbw+8,bytes);
    cbw[12]=0x80;cbw[14]=10; // LUN 0, data IN, ten-byte CDB
    cbw[15]=capacity?0x25:0x28; // READ CAPACITY(10) / READ(10)
    if(!capacity) {
        for(unsigned i=0;i<4;++i) cbw[17+i]=uint8_t(lba>>(24-i*8));
        cbw[22]=uint8_t(sectors>>8);cbw[23]=uint8_t(sectors);
    }
    // Any timeout, stall, short data, tag mismatch, or failed CSW latches
    // failure. No retry, recovery writes or new command on a broken pipe.
    if(packet(context,false,ep.out,out_toggle,cbw,sizeof cbw)!=int(sizeof cbw)) {
        enabled=false;return false;
    }
    out_toggle^=1;
    if(!capacity&&burst){
        if(burst(context,ep.in,in_toggle,data,bytes)!=int(bytes)){enabled=false;return false;}
        in_toggle^=(bytes/64)&1u;
    }else for(unsigned i=0;i<bytes;) {
        unsigned n=bytes-i>64?64:bytes-i;
        if(packet(context,true,ep.in,in_toggle,data+i,n)!=int(n)) { enabled=false;return false; }
        in_toggle^=1;i+=n;
    }
    uint8_t csw[13]{};
    if(packet(context,true,ep.in,in_toggle,csw,sizeof csw)!=int(sizeof csw) ||
       le32(csw)!=0x53425355 || le32(csw+4)!=current || le32(csw+8) || csw[12]) {
        enabled=false;return false;
    }
    in_toggle^=1;
    return true;
}
bool Reader::open() {
    uint8_t data[8]{};
    if(blocks || !command(true,0,0,data)) { enabled=false;return false; }
    uint32_t last=be32(data);
    if(last==0xffffffff || last<1 || be32(data+4)!=sector_size) {
        enabled=false;return false;
    }
    blocks=last+1;
    return true;
}
bool Reader::read(uint32_t lba,uint8_t (&data)[sector_size]) {
    if(!enabled || lba>=blocks) return false;
    return command(false,lba,1,data);
}
bool Reader::read_blocks(uint32_t lba,unsigned count,uint8_t* data,unsigned capacity){
    if(!enabled||!data||!count||count>max_burst_sectors||
       (!burst&&count!=1)||lba>=blocks||count>blocks-lba||
       capacity<count*sector_size)return false;
    return command(false,lba,count,data);
}
}
