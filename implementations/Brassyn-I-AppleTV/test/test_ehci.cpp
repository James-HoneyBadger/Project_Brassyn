// SPDX-License-Identifier: GPL-3.0-only
#include "ehci.hpp"
#include <cassert>
#include <cstdio>
int main(){
    using namespace hbboot::ehci;
    QueueWords q{};
    assert(queue_words({0,0,64,Speed::high,0,0},false,q));
    assert(q.endpoint==0x0040e000 && q.capabilities==0x40000000);
    // The physical topology: low-speed boot keyboard downstream port 4.
    assert(queue_words({5,1,8,Speed::low,1,4},true,q));
    assert(q.endpoint==0x00085105 && q.capabilities==0x42011c01);
    assert(queue_words({0,0,8,Speed::low,1,4},false,q));
    assert(q.endpoint==0x0808d000 && q.capabilities==0x42010000);
    assert(!queue_words({5,1,8,Speed::low,0,4},true,q));
    assert(!queue_words({5,1,16,Speed::low,1,4},true,q));
    assert(!queue_words({5,1,8,Speed::low,1,9},true,q));
    assert(!queue_words({5,1,8,Speed::high,1,4},true,q));
    assert(!queue_words({5,0,8,Speed::low,1,4},true,q));
    assert(token(2,8,0)==0x00080e80);
    assert(token(1,8,1)==0x80080d80);
    puts("PASS: EHCI split/async queue words, low-speed limits, route validation");
}
