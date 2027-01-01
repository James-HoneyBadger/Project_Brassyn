/* SPDX-License-Identifier: GPL-3.0-only */
/* Candidate only: release stopped EHCI ports before NT initializes UHCI. */
#include <stdint.h>
typedef uint32_t U;
__declspec(dllimport) U __stdcall HalGetBusDataByOffset(U,U,U,void*,U,U);
__declspec(dllimport) void *__stdcall MmMapIoSpace(uint64_t,U,U);
__declspec(dllimport) void __stdcall MmUnmapIoSpace(void*,U);
__declspec(dllimport) void __stdcall KeStallExecutionProcessor(U);
static int pci_read(U slot,U off,U *val){
    return HalGetBusDataByOffset(4,0,slot,val,off,4)==4;
}
/* Return 1 if released, 2 if already clear, 0 if not qualified. */
int hb_usb_companion_route(void){
    U slot=0xffffffff, id, cls, cmd, bar, hit=0;
    for(U dev=0;dev<32;dev++)for(U fn=0;fn<8;fn++){
        U s=dev|(fn<<5);
        if(!pci_read(s,0,&id))continue;
        if(id!=0x27cc8086u
#ifdef HB_COMPANION_EMULATOR
           && id!=0x24cd8086u
#endif
          )continue;
        if(!pci_read(s,8,&cls)||(cls>>8)!=0x0c0320u)continue;
        slot=s;hit++;
    }
    if(hit!=1 || !pci_read(slot,4,&cmd) || (cmd&6)!=2 ||
       !pci_read(slot,0x10,&bar) || (bar&15) || !bar || bar==0xffffffff)return 0;
    volatile unsigned char *cap=MmMapIoSpace((uint64_t)bar,4096,0);
    if(!cap)return 0;
    U len=cap[0];U vers=*(volatile uint16_t*)(cap+2);
    U ports=(*(volatile U*)(cap+4))&15;
    int result=0;
    if(len>=0x10&&len<=0x80&&!(len&3)&&vers>=0x100&&vers<=0x110&&ports){
        volatile U *op=(volatile U*)(cap+len);
        /* No ownership change unless stopped, no schedules/interrupts, no DMA. */
        if(!(op[0]&0x33)&&((op[1]&0xd010)==0x1000)&&!op[2]){
            if(op[0x40/4]==0)result=2;
            else if(op[0x40/4]==1){
                op[0x40/4]=0;
                if(op[0x40/4]==0){KeStallExecutionProcessor(20000);result=1;}
            }
        }
    }
    MmUnmapIoSpace((void*)cap,4096);
    return result;
}
