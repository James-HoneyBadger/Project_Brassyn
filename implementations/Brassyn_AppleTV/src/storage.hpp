// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stddef.h>
#include <stdint.h>
namespace hbboot::storage {
constexpr unsigned sector_size=512;
struct Endpoint { uint8_t config{}, in{}, out{}; };
bool select(const uint8_t* descriptor,size_t bytes,Endpoint& ep);
// Transport only accepts a command wrapper generated internally, or data IN.
// No arbitrary SCSI opcode or data-OUT API is exposed to the caller.
using Packet=int (*)(void* context,bool in,unsigned ep,unsigned toggle,uint8_t* data,unsigned length);
constexpr unsigned max_burst_sectors=32;
using Burst=int (*)(void* context,unsigned ep,unsigned toggle,uint8_t* data,unsigned length);
struct Cursor { Endpoint ep{};unsigned in_toggle{},out_toggle{};uint32_t tag{},blocks{};bool enabled{}; };
class Reader {
    Endpoint ep;
    Packet packet;
    void* context;
    Burst burst=nullptr;
    unsigned in_toggle=0,out_toggle=0;
    uint32_t tag=0, blocks=0;
    bool enabled=true;
    bool command(bool capacity,uint32_t lba,unsigned sectors,uint8_t* data);
public:
    Reader(Endpoint e,Packet p,void* c,Burst b=nullptr):ep(e),packet(p),context(c),burst(b){}
    Reader(Cursor s,Packet p,void* c,Burst b=nullptr):ep(s.ep),packet(p),context(c),burst(b),in_toggle(s.in_toggle),out_toggle(s.out_toggle),tag(s.tag),blocks(s.blocks),enabled(s.enabled){}
    Cursor cursor() const {return {ep,in_toggle,out_toggle,tag,blocks,enabled};}
    bool open();
    uint32_t sectors() const { return enabled?blocks:0; }
    bool read(uint32_t lba,uint8_t (&data)[sector_size]);
    bool read_blocks(uint32_t lba,unsigned count,uint8_t* data,unsigned capacity);
};
}
