// SPDX-License-Identifier: GPL-3.0-or-later
// P3 SD-backed diagnostic ATA bridge, scratch-only write.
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
#include "p3-payload.h"
#include <circle/interrupt.h>
#include <circle/logger.h>
#include <SDCard/emmc.h>
#include <fatfs/ff.h>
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
void abort() { report("P3 CPU ABORT\n"); halt(); for(;;) {} }
ProbeDiagnostic *freopen(const char *,const char *,ProbeDiagnostic *) { abort(); return nullptr; }
void setlinebuf(ProbeDiagnostic *) { abort(); }
int clock_gettime(int clock, struct timespec *ts) {
    if(clock!=CLOCK_MONOTONIC || !ts) return -1;
    auto us=CTimer::GetClockTicks64(); ts->tv_sec=us/1000000; ts->tv_nsec=(us%1000000)*1000; return 0;
}
int usleep(unsigned int n) { CTimer::SimpleusDelay(n); return 0; }
}
struct Probe { unsigned result,stage,dlab; char serial[256]; size_t used; unsigned count,lba,head,word,reads,writes; bool active,error,writing; FIL *disk; alignas(4) u8 sector[512]; };
static u8 in8(void *ctx,int port) {
    auto *p=static_cast<Probe *>(ctx);
    if(port==0x3fd) return 0x60;
    if(port==0x1f7 || port==0x3f6) return p->error?0x41:p->active?0x48:0x40;
    return 0;
}
static u16 in16(void *ctx,int port) {
    auto *p=static_cast<Probe *>(ctx);
    if(port!=0x1f0 || !p->active || p->writing || p->word>=256) { p->error=true; return 0xffff; }
    unsigned off=p->word++*2;
    u16 value=p->sector[off] | (u16(p->sector[off+1])<<8);
    if(p->word==256) { p->active=false; ++p->reads; }
    return value;
}
static void out16(void *ctx,int port,u16 value) {
    auto *p=static_cast<Probe *>(ctx);
    if(port!=0x1f0 || !p->active || !p->writing || p->word>=256) { p->error=true; return; }
    unsigned off=p->word++*2;
    p->sector[off]=value; p->sector[off+1]=value>>8;
    if(p->word==256) {
        UINT n=0;
        p->error=f_lseek(p->disk,1536)!=FR_OK || f_write(p->disk,p->sector,512,&n)!=FR_OK || n!=512 || f_sync(p->disk)!=FR_OK;
        if(!p->error) ++p->writes;
        p->active=false;
    }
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
        p->error=(value!=0x20 && value!=0x30) || p->count!=1 || p->lba>=4 || (p->head&0xf0)!=0xe0 || p->active || (value==0x30 && p->lba!=3);
        p->writing=value==0x30;
        if(!p->error && !p->writing) {
            UINT n=0;
            p->error=f_lseek(p->disk,p->lba*512)!=FR_OK || f_read(p->disk,p->sector,512,&n)!=FR_OK || n!=512;
        }
        p->active=!p->error; p->word=0;
    }
}
int main() {
    CActLED led; CKernelOptions options; CDeviceNameService devices;
    CScreenDevice screen(options.GetWidth(),options.GetHeight()); CSerialDevice serial;
    if(serial.Initialize(115200)) uart=&serial;
    if(screen.Initialize()) display=&screen;
    report("\nBRASSYN III - P3 SD-BACKED ATA PROBE\nARM64 bare metal / minimal BIOS / disposable disk file\nNo Windows guest.\n");
    CInterruptSystem irq; CTimer timer(&irq); CLogger logger(options.GetLogLevel(),&timer);
    CEMMCDevice sd(&irq,&timer,&led);
    if(!logger.Initialize(&serial) || !irq.Initialize() || !timer.Initialize() || !sd.Initialize()) {
        report("P3 SD INITIALIZATION FAIL\n"); halt(); return EXIT_HALT;
    }
    FATFS fs{}; FIL disk{};
    if(f_mount(&fs,"SD:",1)!=FR_OK || f_open(&disk,"SD:/p3disk.img",FA_READ|FA_WRITE)!=FR_OK || f_size(&disk)!=2048) {
        report("P3 DISK OPEN/SIZE FAIL\n"); halt(); return EXIT_HALT;
    }
    report("P3 SD FAT MOUNT / DISK OPEN PASS\n");
    
    constexpr size_t bytes=128ul*1024*1024;
    char *ram=static_cast<char *>(CMemorySystem::HeapAllocate(bytes,HEAP_LOW));
    if(!ram) { report("128 MiB allocation FAILED\n"); halt(); return EXIT_HALT; }
    memset(ram,0,bytes); memcpy(ram+0xf0000,p3_bios,sizeof(p3_bios));
    
    Probe p{}; p.disk=&disk; CPU_CB *cb=nullptr; CPUI386 *cpu=cpui386_new(6,ram,bytes,&cb);
    cpui386_enable_fpu(cpu);
    cb->io=&p; cb->io_read8=in8; cb->io_write8=out8; cb->io_read16=in16; cb->io_write16=out16;
    for(unsigned i=0;i<100000 && !p.result;i++) cpui386_step(cpu,32);
    CPUI386_State state{}; cpui386_get_state(cpu,&state); report(p.serial);
    CString status; status.Format("result=0x%x CR0=%08x CR3=%08x cycles=%ld ATA reads=%u writes=%u\n",p.result,state.cr0,state.cr3,cpui386_get_cycle(cpu),p.reads,p.writes); report(status);
    auto *values=reinterpret_cast<unsigned *>(ram+0xb000);
    status.Format("stage=%u scratch=%08x x87=%08x SSE=%08x SSE2=%08x:%08x\n",p.stage,values[0],values[1],values[3],values[7],values[6]); report(status);
    bool ok=p.result==0x10 && (state.cr0&0x80000001u)==0x80000001u && state.cr3==0x9000 && p.reads==4 && p.writes==1 && !p.error && strstr(p.serial,"P3 BIOS ATA SD WRITE READBACK FPU PASS");
    if(f_close(&disk)!=FR_OK || f_open(&disk,"SD:/p3disk.img",FA_READ)!=FR_OK) ok=false;
    else {
        UINT n=0; alignas(4) unsigned verify[128];
        if(f_lseek(&disk,1536)!=FR_OK || f_read(&disk,verify,512,&n)!=FR_OK || n!=512) ok=false;
        else for(unsigned i=0;i<128;i++) if(verify[i]!=0x33424850) ok=false;
        if(f_close(&disk)!=FR_OK) ok=false;
    }
    f_mount(nullptr,"SD:",0);
    cpui386_delete(cpu); CMemorySystem::HeapFree(ram);
    report(ok?"P3 TINY386 BARE-METAL SD ATA PASS\n":"P3 TINY386 BARE-METAL SD ATA FAIL\n");
    led.Blink(ok?5:2); halt(); return EXIT_HALT;
}
