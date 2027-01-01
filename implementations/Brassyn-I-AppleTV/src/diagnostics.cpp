// SPDX-License-Identifier: GPL-3.0-only
#include "diagnostics.hpp"
namespace hbboot {
namespace {
void line(atv_console& c,const char* s){atv_console_write(&c,s);atv_console_putc(&c,'\n');}
void hex(atv_console& c,const char* s,uint32_t v){atv_console_write(&c,s);atv_console_hex(&c,v);}
uint32_t word(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
void rawhex(atv_console& c,uint32_t v){
    const char* digits="0123456789ABCDEF";
    for(unsigned shift=32;shift;shift-=4)atv_console_putc(&c,digits[(v>>(shift-4))&15]);
}
void wide(atv_console& c,const uint8_t* p){rawhex(c,word(p+4));rawhex(c,word(p));}
uint64_t ticks(){uint32_t lo,hi;asm volatile("rdtsc":"=a"(lo),"=d"(hi));return (uint64_t(hi)<<32)|lo;}
void report(atv_console& c,const char* name,const atv_dma_report& r){
    atv_console_write(&c,name);atv_console_write(&c,atv_dma_reason(r.result));atv_console_putc(&c,'\n');
    hex(c,"POOL ",r.pool);hex(c," BYTES ",r.bytes);atv_console_putc(&c,'\n');
}
}
void dma_diagnostics(const atv_boot_info& info,uint32_t args,
                     const atv_dma_report& uhci,const atv_dma_report& ehci,
                     volatile uint32_t* pixels,size_t capacity){
    atv_console c;
    if(!atv_console_init(&c,&info.video,pixels,capacity))return;
    const bool map_ok=atv_map_metadata_valid(&info);
    const unsigned count=map_ok?info.map_bytes/info.map_stride:0;
    // Keep all rows visible, including the final line. At 480p a descriptor
    // occupies two rows; at 720p the entire 64-bit record fits on one row.
    const unsigned lines=c.cols>=72?1:2;
    const unsigned per=c.rows>17?(c.rows-17)/lines:0;
    const unsigned pages=count&&per?(count+per-1)/per:1;
    unsigned page=0;
    for(;;){
        atv_console_clear(&c);
        line(c,"HB_BOOT EFI DMA DIAGNOSTICS - READ ONLY");
        report(c,"UHCI: ",uhci);report(c,"EHCI: ",ehci);
        hex(c,"CR0 ",uhci.cr0);hex(c," ARGS ",args);atv_console_putc(&c,'\n');
        hex(c,"KBASE ",info.kernel_addr);hex(c," SIZE ",info.kernel_bytes);atv_console_putc(&c,'\n');
        hex(c,"IMAGE END ",uhci.image_end);atv_console_putc(&c,'\n');
        hex(c,"MAP ",info.map_addr);hex(c," SIZE ",info.map_bytes);atv_console_putc(&c,'\n');
        hex(c,"STRIDE ",info.map_stride);hex(c," VER ",info.map_version);atv_console_putc(&c,'\n');
        hex(c,"TREE ",info.tree_addr);hex(c," SIZE ",info.tree_bytes);atv_console_putc(&c,'\n');
        hex(c,"SYSTEM TABLE ",info.system_table);atv_console_putc(&c,'\n');
        atv_console_write(&c,"EFI DESCRIPTORS ");atv_console_uint(&c,count);
        atv_console_write(&c," PAGE ");atv_console_uint(&c,page+1);
        atv_console_putc(&c,'/');atv_console_uint(&c,pages);atv_console_putc(&c,'\n');
        if(!map_ok)line(c,"MAP METADATA INVALID - POINTER NOT READ");
        else if(per){
            line(c,"INDEX TYPE PHYS START - PAGES - ATTRIBUTE");
            auto* map=reinterpret_cast<const uint8_t*>(info.map_addr);
            for(unsigned i=page*per;i<count&&i<(page+1)*per;++i){
                auto* p=map+i*info.map_stride;
                atv_console_uint(&c,i);atv_console_putc(&c,' ');
                rawhex(c,word(p));atv_console_putc(&c,' ');wide(c,p+8);
                if(lines==2)atv_console_putc(&c,'\n');else atv_console_putc(&c,' ');
                wide(c,p+24);atv_console_putc(&c,' ');wide(c,p+32);
                atv_console_putc(&c,'\n');
            }
        }
        line(c,"PHOTOGRAPH EACH PAGE - NO DISK ACCESS");
        if(pages==1)return;
        // No USB or other controller involvement. Approx. 12 seconds at 1 GHz.
        const uint64_t start=ticks();
        while(ticks()-start<UINT64_C(12000000000))asm volatile("pause");
        page=(page+1)%pages;
    }
}
}
