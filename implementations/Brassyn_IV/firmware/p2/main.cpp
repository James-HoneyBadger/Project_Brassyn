// SPDX-License-Identifier: GPL-3.0-or-later
// P2 experimental ROM and read-only ATA disk bridge.
#include <circle/actled.h>
#include <circle/koptions.h>
#include <circle/devicenameservice.h>
#include <circle/screen.h>
#include <circle/serial.h>
#include <circle/memory.h>
#include <circle/startup.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <circle/string.h>
#include <stdarg.h>
#include "time.h"
extern "C" {
#include "i386.h"
}
#include "p2-payload.h"
static CScreenDevice *display;
static CSerialDevice *uart;
static void report(const char *s) {
    if (display) display->Write(s,strlen(s));
    if (uart) uart->Write(s,strlen(s));
}
struct ProbeDiagnostic {};
extern "C" {
ProbeDiagnostic *stderr=nullptr;
int fprintf(ProbeDiagnostic *,const char *fmt,...) {
    va_list args; va_start(args,fmt); CString msg; msg.FormatV(fmt,args); va_end(args);
    report(msg); return strlen(msg);
}
void abort() { report("P2 CPU ABORT\n"); halt(); for(;;) {} }
ProbeDiagnostic *freopen(const char *,const char *,ProbeDiagnostic *) { abort(); return nullptr; }
void setlinebuf(ProbeDiagnostic *) { abort(); }
int clock_gettime(int clock, struct timespec *ts) {
    if(clock!=CLOCK_MONOTONIC || !ts) return -1;
    auto us=CTimer::GetClockTicks64(); ts->tv_sec=us/1000000; ts->tv_nsec=(us%1000000)*1000; return 0;
}
int usleep(unsigned int n) { CTimer::SimpleusDelay(n); return 0; }
}
struct Probe { unsigned result,stage,dlab; char serial[256]; size_t used; unsigned count,lba,head,word,reads; bool active,error; };
static u8 in8(void *ctx,int port) {
    auto *p=static_cast<Probe *>(ctx);
    if(port==0x3fd) return 0x60;
    if(port==0x1f7 || port==0x3f6) return p->error?0x41:p->active?0x48:0x40;
    return 0;
}
static u16 in16(void *ctx,int port) {
    auto *p=static_cast<Probe *>(ctx);
    if(port!=0x1f0 || !p->active || p->word>=256) { p->error=true; return 0xffff; }
    unsigned off=p->lba*512+p->word++*2;
    u16 value=p2_disk[off] | (u16(p2_disk[off+1])<<8);
    if(p->word==256) { p->active=false; ++p->reads; }
    return value;
}
static void out8(void *ctx,int port,u8 value) {
    auto *p=static_cast<Probe *>(ctx);
    if(port==0x3fb) p->dlab=value&0x80;
    if(port==0x3f8 && !p->dlab && p->used+1<sizeof(p->serial)) p->serial[p->used++]=value;
    if(port==0xf4) p->result=value;
    if(port==0xf5) p->stage=value;
    if(port==0x1f2) p->count=value;
    if(port==0x1f3) p->lba=(p->lba&0xffffff00u)|value;
    if(port==0x1f4) p->lba=(p->lba&0xffff00ffu)|(unsigned(value)<<8);
    if(port==0x1f5) p->lba=(p->lba&0xff00ffffu)|(unsigned(value)<<16);
    if(port==0x1f6) {p->head=value; p->lba=(p->lba&0x00ffffffu)|(unsigned(value&15)<<24);}
    if(port==0x1f7) {
        p->error=value!=0x20 || p->count!=1 || p->lba>=2 || (p->head&0xf0)!=0xe0 || p->active;
        p->active=!p->error; p->word=0;
    }
}
int main() {
    CActLED led; CKernelOptions options; CDeviceNameService devices;
    CScreenDevice screen(options.GetWidth(),options.GetHeight()); CSerialDevice serial;
    if(serial.Initialize(115200)) uart=&serial;
    if(screen.Initialize()) display=&screen;
    report("\nBRASSYN III - P2 TINY386 BIOS / ATA / FPU PROBE\nARM64 bare metal / minimal ROM, RAM-backed test disk\nNo SD-backed guest disk or Windows guest.\n");
    constexpr size_t bytes=128ul*1024*1024;
    char *ram=static_cast<char *>(CMemorySystem::HeapAllocate(bytes,HEAP_LOW));
    if(!ram) { report("128 MiB allocation FAILED\n"); halt(); return EXIT_HALT; }
    memset(ram,0,bytes); memcpy(ram+0xf0000,p2_bios,sizeof(p2_bios));
    
    Probe p{}; CPU_CB *cb=nullptr; CPUI386 *cpu=cpui386_new(6,ram,bytes,&cb);
    cpui386_enable_fpu(cpu);
    cb->io=&p; cb->io_read8=in8; cb->io_write8=out8; cb->io_read16=in16;
    for(unsigned i=0;i<100000 && !p.result;i++) cpui386_step(cpu,32);
    CPUI386_State state{}; cpui386_get_state(cpu,&state); report(p.serial);
    CString status; status.Format("result=0x%x CR0=%08x CR3=%08x cycles=%ld ATA reads=%u\n",p.result,state.cr0,state.cr3,cpui386_get_cycle(cpu),p.reads); report(status);
    auto *values=reinterpret_cast<unsigned *>(ram+0xb000);
    status.Format("stage=%u scratch=%08x x87=%08x SSE=%08x SSE2=%08x:%08x\n",p.stage,values[0],values[1],values[3],values[7],values[6]); report(status);
    bool ok=p.result==0x10 && (state.cr0&0x80000001u)==0x80000001u && state.cr3==0x9000 && p.reads==2 && !p.error && strstr(p.serial,"P2 BIOS ATA PM PAGING X87 FXSR SSE SSE2 PASS");
    cpui386_delete(cpu); CMemorySystem::HeapFree(ram);
    report(ok?"P2 TINY386 BARE-METAL BIOS ATA FPU PASS\n":"P2 TINY386 BARE-METAL BIOS ATA FPU FAIL\n");
    led.Blink(ok?5:2); halt(); return EXIT_HALT;
}
