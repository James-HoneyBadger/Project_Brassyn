// SPDX-License-Identifier: GPL-3.0-or-later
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
#include <circle/interrupt.h>
#include <circle/logger.h>
#include <circle/usb/usbhcidevice.h>
#include <circle/usb/usbkeyboard.h>
#include <circle/input/mouse.h>
#include <circle/spinlock.h>
#include <SDCard/emmc.h>
#include <fatfs/ff.h>
#include <stdarg.h>
#include <sys/types.h>
#include <time.h>
extern "C" {
#include "pc.h"
#include "misc.h"
}
extern "C" void hb_pic_trace(PicState2 *);
extern "C" void hb_rtc_trace(CMOS *);
static CScreenDevice *display;
static CSerialDevice *uart;
static bool guest_display_active;
static void report(const char *s) {
    if(display && !guest_display_active) display->Write(s,strlen(s));
    if(uart) uart->Write(s,strlen(s));
}
// P6 fixed-capacity sparse disk, stored in one FAT32 file. Map entries are
// little-endian slot numbers (1-based); zero represents a logical zero block.
static constexpr unsigned sparse_block=65536;
struct HBFile {
    FIL file; bool active,writable;
    uint64_t position,logical_size;
    uint32_t *map,blocks,slots,data_offset;
    uint8_t *used,*scratch;
};
static_assert(sizeof(off_t)>=8,"large virtual disk needs 64-bit offsets");
static bool read_at(FIL *f,uint32_t pos,void *buf,unsigned size) {
    UINT n=0;return f_lseek(f,pos)==FR_OK && f_read(f,buf,size,&n)==FR_OK && n==size;
}
static bool write_at(FIL *f,uint32_t pos,const void *buf,unsigned size) {
    UINT n=0;return f_lseek(f,pos)==FR_OK && f_write(f,buf,size,&n)==FR_OK && n==size;
}
static void clear_sparse(HBFile &h) {
    free(h.map);free(h.used);free(h.scratch);
    h.map=nullptr;h.used=nullptr;h.scratch=nullptr;
}
static bool init_disk(HBFile &h) {
    struct Header { char magic[8]; uint32_t version,block,count,slots; uint64_t size; } hdr;
    if(!read_at(&h.file,0,&hdr,sizeof hdr))return false;
    h.position=0;h.logical_size=f_size(&h.file);
    if(memcmp(hdr.magic,"HBSPARSE",8))return f_lseek(&h.file,0)==FR_OK;
    if(hdr.version!=1 || hdr.block!=sparse_block || !hdr.size ||
       hdr.size>32ULL*1024*1024*1024 || hdr.size%512 ||
       hdr.count!=(hdr.size+sparse_block-1)/sparse_block || !hdr.slots) return false;
    uint64_t data=(512ULL+4ULL*hdr.count+sparse_block-1)/sparse_block*sparse_block;
    if(data+uint64_t(hdr.slots)*sparse_block!=f_size(&h.file))return false;
    h.blocks=hdr.count;h.slots=hdr.slots;h.data_offset=data;h.logical_size=hdr.size;
    h.map=(uint32_t*)malloc(h.blocks*4);h.used=(uint8_t*)malloc(h.slots+1);
    h.scratch=(uint8_t*)malloc(sparse_block);
    if(!h.map || !h.used || !h.scratch || !read_at(&h.file,512,h.map,h.blocks*4))return false;
    memset(h.used,0,h.slots+1);
    for(unsigned i=0;i<h.blocks;i++){
        unsigned slot=h.map[i];
        if(slot>h.slots || (slot && h.used[slot]))return false;
        if(slot)h.used[slot]=1;
    }
    return true;
}
static uint64_t sparse_reads,sparse_writes;
static unsigned sparse_transfer(HBFile &h,void *buf,unsigned bytes,bool write) {
    unsigned done=0;
    auto *p=(uint8_t*)buf;
    while(done<bytes){
        unsigned idx=h.position/sparse_block,offset=h.position%sparse_block;
        unsigned n=bytes-done;if(n>sparse_block-offset)n=sparse_block-offset;
        unsigned slot=h.map[idx];
        if(!slot && write){
            for(slot=1;slot<=h.slots && h.used[slot];slot++){}
            if(slot>h.slots)break;
            memset(h.scratch,0,sparse_block);memcpy(h.scratch+offset,p+done,n);
            uint32_t loc=h.data_offset+(slot-1)*sparse_block;
            // Publish the mapping only after the initialized payload is durable.
            if(!write_at(&h.file,loc,h.scratch,sparse_block) || f_sync(&h.file)!=FR_OK)break;
            uint32_t entry=slot;
            if(!write_at(&h.file,512+idx*4,&entry,4) || f_sync(&h.file)!=FR_OK){
                h.writable=false;break;
            }
            h.map[idx]=slot;h.used[slot]=1;
        }else if(!slot)memset(p+done,0,n);
        else{
            uint32_t loc=h.data_offset+(slot-1)*sparse_block+offset;
            if(write ? (!write_at(&h.file,loc,p+done,n)||f_sync(&h.file)!=FR_OK)
                     : !read_at(&h.file,loc,p+done,n))break;
        }
        h.position+=n;done+=n;
    }
    if(write)sparse_writes+=done;else sparse_reads+=done;
    return done;
}
static HBFile handles[3];
extern "C" {
HBFile *hb_stderr=nullptr,*hb_stdout=nullptr;
int hb_fprintf(HBFile *,const char *fmt,...) {
    va_list args; va_start(args,fmt); CString msg; msg.FormatV(fmt,args); va_end(args);
    report(msg);return strlen(msg);
}
int hb_printf(const char *fmt,...) {
    va_list args; va_start(args,fmt); CString msg; msg.FormatV(fmt,args); va_end(args);
    report(msg);return strlen(msg);
}
int hb_putchar(int ch) { char s[]={char(ch),0}; if(uart) uart->Write(s,1); return ch; }
int _write(int fd,const void *buf,size_t n) {if((fd==1||fd==2)&&uart){uart->Write(buf,n);return n;}return -1;}
int _read(int,void *,size_t){return -1;}
int _close(int){return -1;}
off_t _lseek(int,off_t,int){return -1;}
void *_sbrk(ptrdiff_t){return (void*)-1;}
char *strdup(const char *s){size_t n=strlen(s)+1;char *p=(char*)malloc(n);if(p)memcpy(p,s,n);return p;}
void hb_perror(const char *s) { report(s);report(": file error\n"); }
void abort() { report("P4 CPU ABORT\n"); halt(); for(;;) {} }
void exit(int) { abort(); }
HBFile *hb_freopen(const char *,const char *,HBFile *) { return nullptr; }
void hb_setlinebuf(HBFile *) {}
HBFile *hb_fopen(const char *name,const char *mode) {
    unsigned slot;
    if(!strcmp(name,"SD:/BIOS.BIN")) slot=0;
    else if(!strcmp(name,"SD:/VGABIOS.BIN")) slot=1;
    else if(!strcmp(name,"SD:/DOSDISK.IMG")) slot=2;
    else return nullptr;
    bool writable=!strcmp(mode,"r+b") && slot==2;
    if(!writable && strcmp(mode,"rb")) return nullptr;
    auto &h=handles[slot];
    if(h.active || f_open(&h.file,name,FA_READ|(writable?FA_WRITE:0))!=FR_OK) return nullptr;
    h.active=true;h.writable=writable;
    if(slot==2 && !init_disk(h)){clear_sparse(h);f_close(&h.file);h.active=false;return nullptr;}
    return &h;
}
int hb_fclose(HBFile *h) {
    if(!h || !h->active) return -1;
    auto r=f_close(&h->file);clear_sparse(*h);h->active=false;return r==FR_OK?0:-1;
}
size_t hb_fread(void *buf,size_t size,size_t count,HBFile *h) {
    if(!h || !h->active || !size || count>0xffffffffu/size) return 0;
    if(h->map){
        unsigned bytes=size*count;
        if(bytes>h->logical_size-h->position)bytes=h->logical_size-h->position;
        return sparse_transfer(*h,buf,bytes,false)/size;
    }
    UINT n=0;return f_read(&h->file,buf,size*count,&n)==FR_OK?n/size:0;
}
size_t hb_fwrite(const void *buf,size_t size,size_t count,HBFile *h) {
    if(!h || !h->active || !h->writable || !size || count>0xffffffffu/size) return 0;
    if(h->map){
        if(size*count>h->logical_size-h->position)return 0;
        return sparse_transfer(*h,const_cast<void*>(buf),size*count,true)/size;
    }
    if(size*count>f_size(&h->file)-f_tell(&h->file))return 0;
    UINT n=0;return f_write(&h->file,buf,size*count,&n)==FR_OK && f_sync(&h->file)==FR_OK?n/size:0;
}
int hb_fseeko(HBFile *h,off_t off,int whence) {
    if(!h || !h->active) return -1;
    int64_t pos=off;
    if(h->map){
        if(whence==1)pos+=h->position;else if(whence==2)pos+=h->logical_size;else if(whence!=0)return -1;
        if(pos<0 || uint64_t(pos)>h->logical_size)return -1;
        h->position=pos;return 0;
    }
    if(whence==1) pos+=f_tell(&h->file);else if(whence==2) pos+=f_size(&h->file);else if(whence!=0) return -1;
    return pos>=0 && uint64_t(pos)<=f_size(&h->file) && f_lseek(&h->file,pos)==FR_OK?0:-1;
}
off_t hb_ftello(HBFile *h) {return h && h->active?(h->map?off_t(h->position):off_t(f_tell(&h->file))):-1;}
int hb_fflush(HBFile *h) { return h && h->active && h->writable && f_sync(&h->file)!=FR_OK?-1:0;}
int clock_gettime(clockid_t clock,struct timespec *ts) {
    if(clock!=CLOCK_MONOTONIC || !ts) return -1;
    auto us=CTimer::GetClockTicks64();ts->tv_sec=us/1000000;ts->tv_nsec=(us%1000000)*1000;return 0;
}
int usleep(useconds_t n) {CTimer::SimpleusDelay(n);return 0;}
time_t time(time_t *t) {time_t v=1798560000+CTimer::GetClockTicks64()/1000000;if(t)*t=v;return v;}
uint32_t get_uticks() {return CTimer::GetClockTicks64();}
void *pcmalloc(long size) {void *p=size>0?malloc(size):nullptr;if(!p)abort();return p;}
void *bigmalloc(size_t size) {void *p=CMemorySystem::HeapAllocate(size,HEAP_LOW);if(!p)abort();return p;}
int load_rom(void *mem,const char *name,uword addr,int backward) {
    HBFile *h=hb_fopen(name,"rb");if(!h)return -1;
    unsigned n=f_size(&h->file);
    if(!n || n>262144 || (backward && n>addr)){hb_fclose(h);return -1;}
    if(hb_fread((char*)mem+(backward?addr-n:addr),1,n,h)!=n){hb_fclose(h);return -1;}
    hb_fclose(h);return n;
}
}
// VGA renderer produces XRGB8888; Circle's display is normally RGB565.
extern "C" int hb_vga_mode(VGAState *);
static constexpr unsigned guest_width=720,guest_height=480;
static PC *guest_pc;
static u32 *guest_pixels;
static bool graphics_active;
static unsigned next_frame;
static void redraw(void *,int,int,int,int) {
    if(!display || !guest_pc || hb_vga_mode(guest_pc->vga)!=2)return;
    auto *fb=display->GetFrameBuffer();
    if(!fb || fb->GetDepth()!=16)return;
    if(!graphics_active){
        display->Write("\033[?25l",6);
        graphics_active=true;
        if(uart)uart->Write("P5 VGA GRAPHICS ACTIVE\n",23);
    }
    unsigned now=get_uticks();
    if(int32_t(now-next_frame)<0)return;
    next_frame=now+33333; // cap HDMI copies to 30 Hz; guest retrace is independent
    unsigned w=fb->GetWidth(),h=fb->GetHeight(),pitch=fb->GetPitch();
    if(!w || !h || pitch<w*2 || uint64_t(pitch)*h>fb->GetSize())return;
    // Keep pixels square; center the guest in the physical framebuffer.
    unsigned dw=w,dh=unsigned(uint64_t(w)*guest_height/guest_width);
    if(dh>h){dh=h;dw=unsigned(uint64_t(h)*guest_width/guest_height);}
    if(!dw || !dh)return;
    unsigned ox=(w-dw)/2,oy=(h-dh)/2;
    auto *base=(u8*)(uintptr)fb->GetBuffer();
    for(unsigned y=0;y<h;y++){
        auto *dst=(u16*)(base+y*pitch);
        if(y<oy || y>=oy+dh){memset(dst,0,w*2);continue;}
        auto *src=guest_pixels+unsigned(uint64_t(y-oy)*guest_height/dh)*guest_width;
        for(unsigned x=0;x<w;x++){
            u32 c=x<ox || x>=ox+dw?0:src[unsigned(uint64_t(x-ox)*guest_width/dw)];
            dst[x]=u16(((c>>8)&0xf800)|((c>>5)&0x07e0)|((c>>3)&0x001f));
        }
    }
}
extern "C" int hb_vga_text_cursor(VGAState *,unsigned *,unsigned *,unsigned *);
static char last[2026];
static unsigned last_row=~0u,last_col=~0u;
static bool last_visible=false;
static void move_cursor(unsigned row,unsigned col) {
    CString pos;pos.Format("\033[%u;%uH",row+1,col+1);
    display->Write(pos,strlen(pos));
}
static void snapshot(PC *pc) {
    if(hb_vga_mode(pc->vga)!=1)return;
    if(graphics_active){
        graphics_active=false;last[0]=0;last_row=~0u;last_col=~0u;
        if(uart)uart->Write("P5 VGA TEXT RESTORED\n",21);
    }
    char text[2026];unsigned k=0,start,row,col;
    bool visible=hb_vga_text_cursor(pc->vga,&start,&row,&col);
    if(start+2000u>unsigned(pc->vga_mem_size)/4)start=0;
    for(unsigned y=0;y<25;y++){
        for(unsigned x=0;x<80;x++){unsigned char c=pc->vga_mem[(start+y*80+x)*4];text[k++]=c>=32 && c<127?c:' ';}
        text[k++]='\n';
    }
    text[k]=0;
    bool changed=strcmp(text,last)!=0;
    bool cursor_changed=row!=last_row || col!=last_col || visible!=last_visible;
    if(!changed && !cursor_changed)return;
    if(changed)memcpy(last,text,sizeof last);
    last_row=row;last_col=col;last_visible=visible;
    if(uart){
        if(changed){uart->Write("\n--- VGA TEXT ---\n",18);uart->Write(text,k);}
        CString info;info.Format("VGA CURSOR row=%u col=%u visible=%u\n",row+1,col+1,unsigned(visible));
        uart->Write(info,strlen(info));
    }
    if(display){
        display->Write("\033[?25l",6);
        if(changed){
            display->Write("\033[H\033[J",6);
            // Position each row explicitly; avoid trailing newline and accidental scroll.
            for(unsigned y=0;y<25 && y<display->GetRows();y++){
                unsigned n=80;const char *line=text+y*81;
                while(n && line[n-1]==' ')n--;
                if(n){move_cursor(y,0);display->Write(line,n);}
            }
        }
        if(visible && row<display->GetRows() && col<display->GetColumns()){
            move_cursor(row,col);display->Write("\033[?25h",6);
        }
    }
}
// USB HID boot reports are copied under an IRQ-safe lock. Guest key injection stays in the main loop.
static CSpinLock key_lock;
static u8 pending_keys[6], pending_mods;
static void key_report(u8 mods,const u8 keys[6]) {
    key_lock.Acquire();pending_mods=mods;memcpy(pending_keys,keys,6);key_lock.Release();
}
static unsigned keycode(unsigned hid) {
    static const u8 letters[]={30,48,46,32,18,33,34,35,23,36,37,38,50,49,24,25,16,19,31,20,22,47,17,45,21,44};
    static const u8 common[]={28,1,14,15,57,12,13,26,27,43,0,39,40,41,51,52,53,58};
    if(hid>=4 && hid<=29)return letters[hid-4];
    if(hid>=30 && hid<=39)return hid-28;
    if(hid>=40 && hid<=57)return common[hid-40];
    if(hid>=58 && hid<=67)return hid+1;
    if(hid==68)return 87;if(hid==69)return 88;
    switch(hid){case 73:return 110;case 74:return 102;case 75:return 104;case 76:return 111;case 77:return 107;case 78:return 109;case 79:return 106;case 80:return 105;case 81:return 108;case 82:return 103;}
    return 0;
}
static bool has_key(const u8 *keys,u8 key){for(unsigned i=0;i<6;i++)if(keys[i]==key)return true;return false;}
static void poll_keys(PC *pc) {
    static u8 prev[6],mods=0;u8 now[6],m;
    key_lock.Acquire();m=pending_mods;memcpy(now,pending_keys,6);key_lock.Release();
    if(has_key(now,1)||has_key(now,2)||has_key(now,3))return; // HID rollover
    static const u8 modcodes[]={29,42,56,125,97,54,100,126};
    for(unsigned i=0;i<6;i++)if(prev[i] && !has_key(now,prev[i]))if(unsigned c=keycode(prev[i]))ps2_put_keycode(pc->kbd,0,c);
    for(unsigned i=0;i<8;i++)if((m^mods)&(1<<i))ps2_put_keycode(pc->kbd,!!(m&(1<<i)),modcodes[i]);
    for(unsigned i=0;i<6;i++)if(now[i] && !has_key(prev,now[i]))if(unsigned c=keycode(now[i]))ps2_put_keycode(pc->kbd,1,c);
    memcpy(prev,now,6);mods=m;
}
// The raw HID callback and the emulation loop have separate ownership of this queue.
struct MouseReport { unsigned buttons; int dx,dy,dz; };
static CSpinLock mouse_lock;
static MouseReport mouse_queue[64];
static unsigned mouse_head,mouse_count,mouse_latest,mouse_sent,mouse_drops;
static CUSBKeyboardDevice *keyboard;
static CMouseDevice *mouse;
static int bounded_add(int a,int b) {int n=a+b;return n>32767?32767:n<-32767?-32767:n;}
static void mouse_report(unsigned buttons,int dx,int dy,int dz) {
    mouse_lock.Acquire();
    buttons &= 7; mouse_latest=buttons;
    if(mouse_count && mouse_queue[(mouse_head+mouse_count-1)%64].buttons==buttons) {
        auto &r=mouse_queue[(mouse_head+mouse_count-1)%64];
        r.dx=bounded_add(r.dx,dx);r.dy=bounded_add(r.dy,dy);r.dz=bounded_add(r.dz,dz);
    } else if(mouse_count<64) {
        mouse_queue[(mouse_head+mouse_count++)%64]={buttons,dx,dy,dz};
    } else {
        // A stalled consumer may lose transitions; reconcile final button state once drained.
        ++mouse_drops;
    }
    mouse_lock.Release();
}
static void mouse_reset() {
    mouse_lock.Acquire();mouse_head=mouse_count=mouse_latest=0;mouse_lock.Release();
}
static void mouse_removed(CDevice *,void *) {mouse=nullptr;mouse_reset();}
static void keyboard_removed(CDevice *,void *) {
    keyboard=nullptr;key_lock.Acquire();pending_mods=0;memset(pending_keys,0,6);key_lock.Release();
}
static void poll_mouse(PC *pc) {
    MouseReport r{};
    mouse_lock.Acquire();
    if(mouse_count) {
        r=mouse_queue[mouse_head];mouse_head=(mouse_head+1)%64;--mouse_count;
    } else r.buttons=mouse_latest;
    mouse_lock.Release();
    mouse_sent=r.buttons;
    // Tiny386 consumes relative screen deltas, inverting Y internally for PS/2.
    // Poll even without new motion so a rate-limited emulated packet can flush.
    ps2_mouse_event(pc->mouse,r.dx,r.dy,r.dz,mouse_sent);
}
int main() {
    CActLED led;CKernelOptions options;CDeviceNameService devices;
    CScreenDevice screen(options.GetWidth(),options.GetHeight());CSerialDevice serial;
    if(serial.Initialize(115200))uart=&serial;if(screen.Initialize())display=&screen;
    report("\nBRASSYN III P10 - TINY386 PC / USB HID LAB\n");
    CInterruptSystem irq;CTimer timer(&irq);CLogger logger(options.GetLogLevel(),&timer);CEMMCDevice sd(&irq,&timer,&led);
    if(!logger.Initialize(&serial)||!irq.Initialize()||!timer.Initialize()||!sd.Initialize())abort();
    CUSBHCIDevice usb(&irq,&timer,TRUE);bool usb_ok=usb.Initialize();
    if(!usb_ok)report("P4 USB initialization unavailable; boot continues\n");
    FATFS fs{};if(f_mount(&fs,"SD:",1)!=FR_OK)abort();
    const char *bios="SD:/BIOS.BIN",*vga="SD:/VGABIOS.BIN",*disk="SD:/DOSDISK.IMG";
    const char *names[]={bios,vga,disk}; for(const char *name:names) {auto h=hb_fopen(name,"rb");if(!h)abort();hb_fclose(h);}
    PCConfig conf{};conf.bios=bios;conf.vga_bios=vga;conf.disks[0]=disk;conf.mem_size=128*1024*1024;conf.vga_mem_size=4*1024*1024;conf.width=720;conf.height=480;conf.cpu_gen=6;conf.fpu=1;conf.fill_cmos=1;
    guest_pixels=(u32*)bigmalloc(guest_width*guest_height*4);
    PC *pc=pc_new(redraw,nullptr,(u8*)guest_pixels,&conf);guest_pc=pc;
    // SeaBIOS QEMU build uses CMOS disk translation, not its normal heuristic.
    // Preserve small legacy DOS geometry; use LBA translation for large disks.
    if(handles[2].logical_size>1024ULL*16*63*512)
        cmos_set(pc->cmos,0x39,1);
    load_bios_and_reset(pc);pc->boot_start_time=get_uticks();guest_display_active=true;
    unsigned next=get_uticks()+500000; unsigned next_trace=get_uticks()+5000000;
    for(;;){pc_step(pc);pc_vga_step(pc);poll_keys(pc);poll_mouse(pc);
        if(int32_t(get_uticks()-next)>=0){
            if(usb_ok){
                usb.UpdatePlugAndPlay();
                auto *k=(CUSBKeyboardDevice*)devices.GetDevice("ukbd1",FALSE);
                auto *m=(CMouseDevice*)devices.GetDevice("mouse1",FALSE);
                if(k && !keyboard){keyboard=k;k->RegisterRemovedHandler(keyboard_removed);k->RegisterKeyStatusHandlerRaw(key_report);report("P10 USB KEYBOARD ATTACHED\n");}
                if(m && !mouse){mouse=m;m->RegisterRemovedHandler(mouse_removed);m->RegisterStatusHandler(mouse_report);report("P10 USB MOUSE ATTACHED\n");}
            }
            snapshot(pc);next=get_uticks()+500000;
            if(int32_t(get_uticks()-next_trace)>=0) {
                CPUI386_State st{};cpui386_get_state(pc->cpu,&st);
                CString trace;trace.Format("P8 CPU ip=%08x sp=%08x cr0=%08x cr3=%08x flags=%08x cycles=%u disk readKiB=%u writeKiB=%u\n",
                    st.ip,st.gpr[4],st.cr0,st.cr3,st.flags,unsigned(cpui386_get_cycle(pc->cpu)),unsigned(sparse_reads/1024),unsigned(sparse_writes/1024));
                report(trace);hb_pic_trace(pc->pic);hb_rtc_trace(pc->cmos);
                if(graphics_active && (st.cr0&0x80000000u) && st.ip>=0x80000000u) {
                    unsigned va=st.ip&~63u, pd=(st.cr3&~4095u)+(va>>22)*4, pde=0,pte=0;
                    if(pd<=unsigned(pc->phys_mem_size)-4)memcpy(&pde,pc->phys_mem+pd,4);
                    unsigned pt=(pde&~4095u)+((va>>12)&1023)*4;
                    if((pde&1) && pt<=unsigned(pc->phys_mem_size)-4)memcpy(&pte,pc->phys_mem+pt,4);
                    unsigned pa=(pte&~4095u)+(va&4095u);
                    if((pte&1) && pa<=unsigned(pc->phys_mem_size)-64) {
                        CString details;details.Format("P8 LOOP va=%08x eax=%08x ecx=%08x edx=%08x ebx=%08x esi=%08x edi=%08x bytes=",va,st.gpr[0],st.gpr[1],st.gpr[2],st.gpr[3],st.gpr[6],st.gpr[7]);
                        report(details);for(unsigned b=0;b<64;b++){CString x;x.Format("%02x",unsigned((unsigned char)pc->phys_mem[pa+b]));report(x);}report("\n");
                    }
                }
                next_trace=get_uticks()+5000000;
            }
        }
    }
}
