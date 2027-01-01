// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "input.hpp"

namespace hbboot::ehci {
enum class Speed : unsigned { full=0, low=1, high=2 };
struct Route { unsigned address{}, endpoint{}, max_packet{}; Speed speed{}; unsigned hub{},port{}; };
struct QueueWords { uint32_t endpoint{}, capabilities{}; };
// EHCI 1.0 QH endpoint characteristics/capabilities. One transaction per
// microframe; split interrupt IN uses start uframe 0 and complete 2..4.
inline bool queue_words(Route r,bool periodic,QueueWords& w) {
    w={};
    if(r.address>127||r.endpoint>15||!r.max_packet||r.max_packet>64||
       unsigned(r.speed)>2||(!periodic&&r.endpoint)||
       (periodic&&!r.endpoint)||(r.speed==Speed::low&&r.max_packet>8))return false;
    if(r.speed==Speed::high) {
        if(r.hub||r.port)return false;
    } else if(!r.hub||r.hub>127||!r.port||r.port>8)return false;
    w.endpoint=r.address|(r.endpoint<<8)|(unsigned(r.speed)<<12)|(1u<<14)|
        (r.max_packet<<16)|(!periodic?(1u<<15):0)|
        (!periodic&&r.speed!=Speed::high?(1u<<27):0);
    w.capabilities=(1u<<30)|(r.hub<<16)|(r.port<<23);
    if(periodic)w.capabilities|=1u|(r.speed!=Speed::high?0x1cu<<8:0);
    return true;
}
inline uint32_t token(unsigned pid,unsigned bytes,unsigned toggle) {
    return (toggle?1u<<31:0)|(bytes<<16)|(3u<<10)|(pid<<8)|0x80u;
}
atv_dma_report dma_probe(const atv_boot_info&, uint32_t args);
bool start(const atv_boot_info&,uint32_t args);
bool poll(Key&);
void append(InputStatus&);
}
