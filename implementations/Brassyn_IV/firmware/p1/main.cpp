// SPDX-License-Identifier: GPL-3.0-or-later
// P1 experimental CPU-only bridge; no PC BIOS or Windows guest.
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
#include "boot-sector.h"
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
void abort() { report("P1 CPU ABORT\n"); halt(); for(;;) {} }
ProbeDiagnostic *freopen(const char *,const char *,ProbeDiagnostic *) { abort(); return nullptr; }
void setlinebuf(ProbeDiagnostic *) { abort(); }
int clock_gettime(int clock, struct timespec *ts) {
    if(clock!=CLOCK_MONOTONIC || !ts) return -1;
    auto us=CTimer::GetClockTicks64(); ts->tv_sec=us/1000000; ts->tv_nsec=(us%1000000)*1000; return 0;
}
int usleep(unsigned int n) { CTimer::SimpleusDelay(n); return 0; }
}
struct Probe { unsigned result,dlab; char serial[256]; size_t used; };
static u8 in8(void *,int port) { return port==0x3fd ? 0x60 : 0; }
static void out8(void *ctx,int port,u8 value) {
    auto *p=static_cast<Probe *>(ctx);
    if(port==0x3fb) p->dlab=value&0x80;
    if(port==0x3f8 && !p->dlab && p->used+1<sizeof(p->serial)) p->serial[p->used++]=value;
    if(port==0xf4) p->result=value;
}
int main() {
    CActLED led; CKernelOptions options; CDeviceNameService devices;
    CScreenDevice screen(options.GetWidth(),options.GetHeight()); CSerialDevice serial;
    if(serial.Initialize(115200)) uart=&serial;
    if(screen.Initialize()) display=&screen;
    report("\nBRASSYN III - P1 TINY386 INTEGER PROBE\nARM64 bare metal / synthetic reset vector\nNo PC BIOS, FPU, SSE, disk or Windows guest.\n");
    constexpr size_t bytes=128ul*1024*1024;
    char *ram=static_cast<char *>(CMemorySystem::HeapAllocate(bytes,HEAP_LOW));
    if(!ram) { report("128 MiB allocation FAILED\n"); halt(); return EXIT_HALT; }
    memset(ram,0,bytes); memcpy(ram+0x7c00,boot_sector,sizeof(boot_sector));
    const unsigned char reset[]={0xea,0x00,0x7c,0x00,0x00}; memcpy(ram+0xffff0,reset,sizeof(reset));
    Probe p{}; CPU_CB *cb=nullptr; CPUI386 *cpu=cpui386_new(6,ram,bytes,&cb);
    cb->io=&p; cb->io_read8=in8; cb->io_write8=out8;
    for(unsigned i=0;i<100000 && !p.result;i++) cpui386_step(cpu,32);
    CPUI386_State state{}; cpui386_get_state(cpu,&state); report(p.serial);
    CString status; status.Format("result=0x%x CR0=%08x CR3=%08x cycles=%ld\n",p.result,state.cr0,state.cr3,cpui386_get_cycle(cpu)); report(status);
    bool ok=p.result==0x10 && (state.cr0&0x80000001u)==0x80000001u && state.cr3==0x9000 && strstr(p.serial,"PM PAGING INTEGER PASS");
    cpui386_delete(cpu); CMemorySystem::HeapFree(ram);
    report(ok?"P1 TINY386 BARE-METAL INTEGER PASS\n":"P1 TINY386 BARE-METAL INTEGER FAIL\n");
    led.Blink(ok?5:2); halt(); return EXIT_HALT;
}
