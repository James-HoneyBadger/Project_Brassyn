// SPDX-License-Identifier: GPL-3.0-only
// Single-controller, one-tier, polling-only USB HID research. No BOT/storage.
#include "ehci.hpp"
#include "hub.hpp"

extern "C" { __attribute__((section(".data.ehci"))) volatile uint32_t hb_ehci_stage=0; __attribute__((section(".data.ehci"))) volatile uint32_t hb_ehci_described=0; }
extern "C" char atv_image_end;
namespace hbboot::ehci {
namespace {
constexpr uint32_t END=1,QH_LINK=2, RUN=1, RESET=2, PSE=16, ASE=32,
    HALTED=0x1000, PSS=0x4000, ASS=0x8000, HSE=0x10;
constexpr unsigned CMD=0,STS=4,INTR=8,FRAME=12,SEGMENT=16,PERIODIC=20,ASYNC=24,
    CONFIG=0x40,PORT=0x44;
constexpr uint32_t CONNECT=1,ENABLE=4,CHANGE=0x2a,OVERCURRENT=0x10,
    PORT_RESET=0x100,POWER=0x1000,OWNER=0x2000;
struct alignas(32) TD { volatile uint32_t next,alt,token,buffer[5],high[5]; };
struct alignas(32) QH { volatile uint32_t horizontal,endpoint,caps,current,next,alt,token,buffer[5],high[5]; };
struct alignas(4096) DMA {
    volatile uint32_t frame[1024];
    QH qh; TD td;
    alignas(4096) uint8_t bytes[4096];
};
__attribute__((section(".data.ehci"))) DMA dma={};
struct Device {
    Route route{};
    input::Device hid{};
    input::ReportState reports{};
    unsigned toggle{},due{};
};
struct Controller {
    uint32_t pci{},mmio{},op{},ports{},clock{},last{};
    bool active{};
    unsigned root{},hub_ports{};
    Device hub{},children[hub::max_ports]{};
};
__attribute__((section(".data.ehci"))) Controller c={};
inline void barrier(){asm volatile("":::"memory");}
inline uint32_t phys(const volatile void* p){return uint32_t(reinterpret_cast<uintptr_t>(p));}
inline uint32_t rd(uint32_t a){return *reinterpret_cast<volatile uint32_t*>(a);}
inline void wr(uint32_t a,uint32_t v){*reinterpret_cast<volatile uint32_t*>(a)=v;barrier();}
inline uint32_t reg(unsigned a){return rd(c.op+a);}
inline void put(unsigned a,uint32_t v){wr(c.op+a,v);}
inline uint32_t in32(uint16_t p){uint32_t v;asm volatile("inl %1,%0":"=a"(v):"Nd"(p));return v;}
inline void out32(uint16_t p,uint32_t v){asm volatile("outl %0,%1"::"a"(v),"Nd"(p):"memory");}
inline void out16(uint16_t p,uint16_t v){asm volatile("outw %0,%1"::"a"(v),"Nd"(p):"memory");}
uint32_t pci(unsigned off){out32(0xcf8,c.pci|(off&0xfc));return in32(0xcfc);}
void pci_command(uint16_t v){out32(0xcf8,c.pci|4);out16(0xcfc,v);}
bool wait_reg(unsigned a,uint32_t mask,uint32_t value){
    for(unsigned i=0;i<3000000;++i){if((reg(a)&mask)==value)return true;asm volatile("pause");}
    return false;
}
void disable(){
    if(c.op){put(INTR,0);put(CMD,0);wait_reg(STS,HALTED,HALTED);}
    if(c.pci)pci_command(uint16_t(pci(4))&~4u);
    c.active=false;c.hub_ports=0;
    for(auto& d:c.children)d={};
}
uint32_t now(){
    uint32_t f=reg(FRAME)&0x3fff;
    c.clock+=(f-c.last)&0x3fff;c.last=f;
    return c.clock/8;
}
uint64_t tsc(){
    uint32_t lo,hi;asm volatile("rdtsc":"=a"(lo),"=d"(hi));
    return (uint64_t(hi)<<32)|lo;
}
bool delay(unsigned ms){
    // The measured physical Pentium M runs at at most 1 GHz. TSC provides
    // a bounded fallback when an emulator stops advancing FRINDEX while
    // both schedules are idle; it is not used to claim real USB timing.
    uint32_t start=now();uint64_t tick=tsc();
#ifdef HB_BOOT_EHCI_QEMU
    uint64_t limit=uint64_t(ms)*4000000u;
#else
    uint64_t limit=uint64_t(ms)*1000000u;
#endif
    for(unsigned n=0;n<40000000;++n){
        if(reg(STS)&(HALTED|HSE))return false;
        if(now()-start>=ms||tsc()-tick>=limit)return true;
        asm volatile("pause");
    }
    return false;
}
bool schedule_off(){
    put(CMD,reg(CMD)&~(ASE|PSE));
    if(!wait_reg(STS,ASS|PSS,0)){disable();return false;}
    return true;
}
int packet(Route route,unsigned pid,unsigned toggle,uint8_t* data,unsigned bytes,bool periodic){
    QueueWords q{};
    if(!c.active||bytes>64||(bytes&&!data)||!queue_words(route,periodic,q)||!schedule_off())return -1;
    for(unsigned i=0;i<bytes;++i)dma.bytes[i]=pid==1?0:data[i];
    auto& td=dma.td;auto& head=dma.qh;
    td.next=END;td.alt=END;
    for(unsigned i=0;i<5;++i){td.buffer[i]=0;td.high[i]=0;head.buffer[i]=0;head.high[i]=0;}
    td.buffer[0]=phys(dma.bytes);td.token=token(pid,bytes,toggle);
    head.horizontal=periodic?END:phys(&head)|QH_LINK;
    head.endpoint=q.endpoint;head.caps=q.capabilities;head.current=0;
    head.next=phys(&td);head.alt=END;head.token=0;
    // A single QH is linked once in each frame, and all buffers are within
    // the validated, file-backed loader image. No live-list mutation.
    barrier();put(CMD,reg(CMD)|(periodic?PSE:ASE));
    if(!wait_reg(STS,periodic?PSS:ASS,periodic?PSS:ASS)){disable();return -1;}
    uint32_t start=now();
    for(unsigned n=0;n<6000000;++n){
        if(!(td.token&0x80u)||now()-start>=(periodic?4u:100u)||reg(STS)&(HALTED|HSE))break;
        asm volatile("pause");
    }
    if(!schedule_off())return -1;
    uint32_t result=td.token;
    if(reg(STS)&(HALTED|HSE)){disable();return -1;}
    if(result&0x80u)return -2; // still active / NAK
    if(result&0x7cu)return -1; // halted / buffer / babble / transaction / missed uframe
    unsigned remaining=(result>>16)&0x7fff;
    if(remaining>bytes){disable();return -1;}
    unsigned got=bytes-remaining;
    if(pid==1)for(unsigned i=0;i<got;++i)data[i]=dma.bytes[i];
    return int(got);
}
int control(Device& d,uint8_t type,uint8_t req,uint16_t value,uint16_t index,uint8_t* data,unsigned len){
    if(len>512||(len&&(!data||!(type&0x80))))return -1;
    uint8_t setup[8]={type,req,uint8_t(value),uint8_t(value>>8),uint8_t(index),uint8_t(index>>8),uint8_t(len),uint8_t(len>>8)};
    Route r=d.route;r.endpoint=0;
    if(packet(r,2,0,setup,8,false)!=8)return -1;
    unsigned n=0,toggle=1;
    while(n<len){
        unsigned want=len-n;if(want>r.max_packet)want=r.max_packet;
        int got=packet(r,1,toggle,data+n,want,false);
        if(got<0)return -1;
        n+=unsigned(got);toggle^=1;
        if(unsigned(got)<want)break;
    }
    if(packet(r,(type&0x80)?0:1,1,nullptr,0,false)!=0)return -1;
    return int(n);
}
bool describe(Device& d,unsigned addr,uint8_t (&b)[512],unsigned& total,uint16_t& vendor,uint16_t& product,bool& is_hub){
    if(control(d,0x80,6,0x0100,0,b,8)!=8||b[0]!=18||b[1]!=1)return false;
    unsigned max=b[7];
    if(d.route.speed==Speed::high?max!=64:(max!=8&&(d.route.speed==Speed::low||(max!=16&&max!=32&&max!=64))))return false;
    d.route.max_packet=max;
    if(control(d,0,5,uint16_t(addr),0,nullptr,0)!=0||!delay(4))return false;
    d.route.address=addr;
    if(control(d,0x80,6,0x0100,0,b,18)!=18||b[0]!=18||b[1]!=1||!b[17])return false;
    is_hub=b[4]==9;vendor=hub::le16(b+8);product=hub::le16(b+10);
    if(is_hub){
        if(d.route.speed!=Speed::high||b[5]||!(b[6]==1||b[6]==2))return false;
    }else if(b[4]!=0&&b[4]!=3)return false;
    if(control(d,0x80,6,0x0200,0,b,9)!=9||b[0]!=9||b[1]!=2)return false;
    total=hub::le16(b+2);
    return total>=9&&total<=sizeof b&&control(d,0x80,6,0x0200,0,b,total)==int(total);
}
bool hub_config(const uint8_t* b,unsigned n,uint8_t& config){
    if(n<9||b[4]!=1||!b[5])return false;
    bool interface=false,endpoint=false,alt0=false;
    for(unsigned pos=9;pos<n;){
        unsigned l=b[pos];if(l<2||l>n-pos)return false;
        auto d=b+pos;
        if(d[1]==4){
            if(l<9||d[2]||d[5]!=9||d[6]||d[7]>2)return false;
            alt0=d[3]==0;
            if(alt0){if(interface||d[4]!=1)return false;interface=true;}
        }else if(d[1]==5&&alt0){
            if(l<7||endpoint||(d[2]&0xf0)!=0x80||!(d[2]&15)||(d[3]&3)!=3)return false;
            endpoint=true;
        }
        pos+=l;
    }
    config=b[5];return interface&&endpoint;
}
bool feature(unsigned p,unsigned f,bool set){
    return p&&p<=c.hub_ports&&control(c.hub,0x23,set?3:1,uint16_t(f),uint16_t(p),nullptr,0)==0;
}
bool port_status(unsigned p,hub::PortStatus& s){
    uint8_t b[4];return p&&p<=c.hub_ports&&control(c.hub,0xa3,0,0,uint16_t(p),b,4)==4&&hub::status(b,4,s);
}
bool changes(unsigned p,uint16_t change){
    for(unsigned b=0;b<5;++b)if((change&(1u<<b))&&!feature(p,16+b,false))return false;
    return true;
}
bool isolate(unsigned p){c.children[p-1]={};return feature(p,hub::port_enable,false);}
bool attach(unsigned p,hub::PortStatus s){
    if(hub::unsafe(s)||!changes(p,s.change))return false;
    if(!(s.status&hub::connected))return true;
    // Avoid configuring any mass-storage interface (including the thumb drive).
    if(!(s.status&hub::powered)||(s.status&(hub::suspended|hub::high_speed)))return isolate(p);
    if((s.status&hub::enabled)&&!isolate(p))return false;
    if(!delay(100)||!port_status(p,s)||hub::unsafe(s))return false;
    if(s.change&1||!(s.status&hub::connected)||!feature(p,hub::port_reset,true)||!delay(60))return isolate(p);
    if(!port_status(p,s)||hub::unsafe(s)||!changes(p,s.change))return false;
    if((s.status&(hub::connected|hub::powered|hub::enabled))!=(hub::connected|hub::powered|hub::enabled)||
       (s.status&(hub::resetting|hub::high_speed)))return isolate(p);
    auto& d=c.children[p-1];d={};
    d.route={0,0,8,(s.status&hub::low_speed)?Speed::low:Speed::full,c.hub.route.address,p};
    uint8_t b[512];unsigned n;uint16_t v,prod;bool is_hub;
    if(!describe(d,p+1,b,n,v,prod,is_hub)||is_hub||
       !input::select_hid(b,n,v,prod,d.route.speed==Speed::low,d.hid)||
       (d.hid.kind!=input::Kind::keyboard&&d.hid.kind!=input::Kind::mouse)||
       control(d,0,9,d.hid.config,0,nullptr,0)!=0||
       control(d,0x21,0x0b,0,d.hid.interface,nullptr,0)!=0)return isolate(p);
    d.due=now();
    return true;
}
bool root_hub(unsigned p){
    c.hub={};c.hub.route={0,0,64,Speed::high,0,0};
    uint8_t b[512];unsigned n;uint16_t v,prod;bool is_hub;uint8_t config;
    if(!describe(c.hub,1,b,n,v,prod,is_hub))return false;
    ++hb_ehci_described;
    if(!is_hub||!hub_config(b,n,config)||
       control(c.hub,0,9,config,0,nullptr,0)!=0)return false;
    int got=control(c.hub,0xa0,6,0x2900,0,b,64);hub::Descriptor h{};
    if(got<0||!hub::descriptor(b,unsigned(got),h))return false;
    if(control(c.hub,0xa0,0,0,0,b,4)!=4||(hub::le16(b)&3)||(hub::le16(b+2)&3))return false;
    c.hub_ports=h.ports;c.root=p;
    for(unsigned i=1;i<=h.ports;++i)if(h.power_mode!=2&&!feature(i,hub::port_power,true))return false;
    if(!delay(h.delay_ms<20?20:h.delay_ms))return false;
    for(unsigned i=1;i<=h.ports;++i){hub::PortStatus s;if(!port_status(i,s)||hub::unsafe(s)||((s.status&hub::enabled)&&!isolate(i)))return false;}
    for(unsigned i=1;i<=h.ports;++i){hub::PortStatus s;if(!port_status(i,s)||!attach(i,s))return false;}
    return true;
}
void root_port(unsigned p,uint32_t set,uint32_t clear){
    unsigned a=PORT+4*p;
    put(a,((reg(a)&~(CHANGE|clear))|set));
}
}
atv_dma_report dma_probe(const atv_boot_info& info,uint32_t args) {
    uint32_t cr0;asm volatile("mov %%cr0,%0":"=r"(cr0));
    atv_dma_report report{phys(&dma),sizeof dma,phys(&atv_image_end),cr0,ATV_DMA_CPU_MODE};
    if((cr0&0x80000001u)==1)
        report.result=atv_dma_check(&info,args,report.image_end,report.pool,report.bytes);
    return report;
}
bool start(const atv_boot_info& info,uint32_t args){
    hb_ehci_stage=1;
    uint32_t cr0;asm volatile("mov %%cr0,%0":"=r"(cr0));
    if((cr0&0x80000001u)!=1||!atv_dma_owned(&info,args,phys(&atv_image_end),phys(&dma),sizeof dma))return false;
    hb_ehci_stage=2;
#ifdef HB_BOOT_EHCI_QEMU
    for(unsigned slot=0;slot<32;++slot)for(unsigned fn=0;fn<8;++fn){
        c.pci=0x80000000u|(slot<<11)|(fn<<8);
        uint32_t id=pci(0);
        if((id==0x24cd8086u||id==0x293a8086u)&&(pci(8)>>8)==0x0c0320u)goto found;
    }
    return false;
found:
#else
    c.pci=0x8000ef00u; // 00:1d.7, exact Apple TV ICH7 EHCI
    if(pci(0)!=0x27cc8086u||(pci(8)>>8)!=0x0c0320u)return false;
#endif
    hb_ehci_stage=3;
    uint32_t bar=pci(0x10);
    if((bar&0xfu)||bar<ATV_RAM_LIMIT||bar>0xfffff000u)return false;
#ifndef HB_BOOT_EHCI_QEMU
    // Observed BAR on this Apple TV. Do not guess at other firmware layouts.
    if(bar!=0x22305000u)return false;
#endif
    hb_ehci_stage=4;
    c.mmio=bar;
    // Enable MMIO only, bus mastering disabled until descriptor validation.
    pci_command((uint16_t(pci(4))|2u)&~4u);
    uint32_t cap=rd(bar),hcs=rd(bar+4),hcc=rd(bar+8);
    unsigned caplen=cap&0xff;
    c.ports=hcs&15;
    if((cap>>16)!=0x100||caplen<0x10||caplen>0x80||(caplen&3)||!c.ports||c.ports>8)return false;
    // Refuse BIOS ownership or enabled legacy SMI rather than steal controller.
    hb_ehci_stage=5;
    unsigned eecp=(hcc>>8)&0xff;
    if(eecp&&(eecp<0x40||(eecp&3)||eecp>0xf8||
       (pci(eecp)&0xff)!=1||(pci(eecp)&0x10000u)||(pci(eecp+4)&0x0000ffffu)))return false;
    hb_ehci_stage=6;
    c.op=bar+caplen;put(INTR,0);put(CMD,0);
    if(!wait_reg(STS,HALTED,HALTED)){disable();return false;}
    put(CMD,RESET);
    if(!wait_reg(CMD,RESET,0)||!wait_reg(STS,HALTED,HALTED)){disable();return false;}
    hb_ehci_stage=7;
    for(unsigned f=0;f<1024;++f)dma.frame[f]=phys(&dma.qh)|QH_LINK;
    dma.qh.horizontal=END;dma.qh.next=END;dma.qh.alt=END;dma.qh.token=0;
    put(SEGMENT,0);put(FRAME,0);put(PERIODIC,phys(dma.frame));put(ASYNC,phys(&dma.qh));
    put(STS,0x3f);barrier();pci_command(uint16_t(pci(4))|6u);
    if((pci(4)&6u)!=6u){disable();return false;}
    hb_ehci_stage=8;
    put(CMD,RUN|(8u<<16));c.active=true;
    if(!delay(2)){disable();return false;}
    hb_ehci_stage=9;
    put(CONFIG,1); // EHCI owns ports; low/full-speed root ports go to companions.
    if(!delay(20)){disable();return false;}
    for(unsigned p=0;p<c.ports;++p){
        if(hcs&(1u<<4))root_port(p,POWER,0);
        uint32_t s=reg(PORT+4*p);
        if(!(s&CONNECT)||(s&OWNER))continue;
        if(s&OVERCURRENT){disable();return false;}
        if((s&0xc00u)==0x400u){root_port(p,OWNER,ENABLE);continue;} // low speed
        root_port(p,PORT_RESET,ENABLE);
        if(!delay(60)){disable();return false;}
        root_port(p,0,PORT_RESET);
        if(!delay(20)){disable();return false;}
        s=reg(PORT+4*p);
        if(!(s&ENABLE)){root_port(p,OWNER,ENABLE);continue;}
        // Exactly one high-speed root hub, no direct high-speed storage traffic.
        if(c.hub_ports||!root_hub(p)){root_port(p,0,ENABLE);if(c.hub_ports){disable();return false;}}
    }
    hb_ehci_stage=10;
    return c.active;
}
bool poll(Key& k){
    if(!c.active)return false;
    if(reg(STS)&(HALTED|HSE)){disable();return false;}
    if(c.hub_ports&&((reg(PORT+4*c.root)&(CONNECT|ENABLE))!=(CONNECT|ENABLE))){disable();return false;}
    // Poll known input endpoints only. A detach/error removes the child;
    // this first candidate requires a reboot to enumerate new devices.
    for(unsigned i=0;i<c.hub_ports;++i){
        auto& d=c.children[i];
        if(d.hid.kind==input::Kind::none||int32_t(now()-d.due)<0)continue;
        uint8_t data[64];Route r=d.route;r.endpoint=d.hid.endpoint;r.max_packet=d.hid.packet;
        int got=packet(r,1,d.toggle,data,d.hid.packet,true);
        d.due=now()+d.hid.interval;
        if(got>=0){d.toggle^=1; if(input::report(d.hid.kind,d.reports,data,unsigned(got),now(),k))return true;}
        else if(got==-1)d.hid={};
    }
    return false;
}
void append(InputStatus& s){
    if(!c.active)return;
    ++s.controllers;
    if(c.hub_ports)++s.hubs;
    for(auto& d:c.children){if(d.hid.kind==input::Kind::keyboard)++s.keyboards;else if(d.hid.kind==input::Kind::mouse)++s.mice;}
}
}
