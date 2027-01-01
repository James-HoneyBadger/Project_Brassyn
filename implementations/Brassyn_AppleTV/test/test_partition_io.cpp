// SPDX-License-Identifier: GPL-3.0-only
#include "partition_io.hpp"
#include <cassert>
using namespace hbboot::partition;
struct Trace { unsigned calls{}, lba{}, count{}; };
bool io(void* ctx, uint32_t lba, uint32_t count, uint8_t*) {
    auto& t=*static_cast<Trace*>(ctx); ++t.calls;t.lba=lba;t.count=count;return true;
}
int main(){
    Slice s{1100000,1048576,312581808};
    Trace t;uint8_t buffer[1024]{};
    assert(transfer(s,8481,1,buffer,sizeof buffer,io,&t));
    assert(t.lba==1108481 && t.calls==1);
    assert(transfer(s,s.sectors-2,2,buffer,sizeof buffer,io,&t));
    assert(t.lba==s.first+s.sectors-2 && t.count==2);
    assert(!transfer(s,s.sectors-1,2,buffer,sizeof buffer,io,&t));
    assert(!transfer(s,0xffffffff,1,buffer,sizeof buffer,io,&t));
    assert(!transfer(s,1,0,buffer,sizeof buffer,io,&t));
    assert(!transfer(s,1,3,buffer,sizeof buffer,io,&t));
    assert(!transfer(Slice{1,10,100},0,1,buffer,sizeof buffer,io,&t));
    assert(!transfer(Slice{90,10,100},0,1,buffer,sizeof buffer,io,&t));
    assert(t.calls==2);
}
