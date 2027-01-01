/* SPDX-License-Identifier: GPL-3.0-only */
#include "bootargs.h"

/* Darwin-era IA-32 boot argument ABI, version 1 revision 4.
 * Read fixed little-endian wire offsets; no Apple header is required.
 * Only the fields used by the read-only probe are decoded.
 */
static uint32_t word(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int atv_ram_range(uint32_t addr, uint32_t size)
{
    return addr >= 0x1000u && size && size <= ATV_RAM_LIMIT &&
           addr <= ATV_RAM_LIMIT - size;
}

int atv_decode_bootargs(const uint8_t *raw, size_t size, struct atv_boot_info *out)
{
    if (!raw || !out || size < ATV_BOOTARGS_MIN)
        return 0;
    if (raw[0] != 4 || raw[1] || raw[2] != 1 || raw[3] || raw[1096] != 32)
        return 0;
    out->revision = 4;
    out->version = 1;
    out->map_addr = word(raw + 1028);
    out->map_bytes = word(raw + 1032);
    out->map_stride = word(raw + 1036);
    out->map_version = word(raw + 1040);
    out->video.base = word(raw + 1044);
    out->video.display = word(raw + 1048);
    out->video.pitch = word(raw + 1052);
    out->video.width = word(raw + 1056);
    out->video.height = word(raw + 1060);
    out->video.depth = word(raw + 1064);
    out->tree_addr = word(raw + 1068);
    out->tree_bytes = word(raw + 1072);
    out->kernel_addr = word(raw + 1076);
    out->kernel_bytes = word(raw + 1080);
    out->system_table = word(raw + 1092);
    return 1;
}

int atv_video_span(const struct atv_video *v, uint32_t *size)
{
    /* The A1218 has at most 256 MiB of ordinary RAM. Reject low addresses
     * rather than accidentally paint into the loader or firmware data.
     * Only the documented 32-bit XRGB-style framebuffer is attempted.
     */
    if (!v || !size || (v->display != 1 && v->display != 2) ||
        v->depth != 32 || v->base < ATV_RAM_LIMIT || (v->base & 3) ||
        v->width < 12 || v->width > 4096 ||
        v->height < 16 || v->height > 2160 ||
        v->pitch < v->width * 4u || v->pitch > 65536u || (v->pitch & 3) ||
        v->height > 32u * 1024u * 1024u / v->pitch)
        return 0;
    uint32_t bytes = v->pitch * v->height;
    if (v->base > UINT32_MAX - bytes)
        return 0;
    *size = bytes;
    return 1;
}

int atv_map_metadata_valid(const struct atv_boot_info *info)
{
    /* Metadata only: this does not establish that the map is complete,
     * nonoverlapping, or safe for a kernel allocator.
     */
    return info && info->map_version == 1 &&
           info->map_stride >= 40 && info->map_stride <= 128 &&
           !(info->map_stride & 7) && !(info->map_addr & 7) &&
           info->map_bytes <= 65536 &&
           atv_ram_range(info->map_addr, info->map_bytes) &&
           info->map_bytes % info->map_stride == 0;
}

static uint64_t wide(const uint8_t *p)
{
    return (uint64_t)word(p) | (uint64_t)word(p+4)<<32;
}
static int overlaps(uint32_t a,uint32_t n,uint32_t b,uint32_t m)
{
    return a < b + m && b < a + n;
}
/* Strong DMA ownership gate: only loaded image pages, never inferred free
 * RAM, firmware metadata, runtime memory or an ambiguous map. */
enum atv_dma_result atv_dma_check_map(const struct atv_boot_info *info,
    uint32_t args,uint32_t end,uint32_t dma,uint32_t bytes,
    const uint8_t *map,size_t map_size)
{
    if(!atv_map_metadata_valid(info)||!map||map_size!=info->map_bytes)
        return ATV_DMA_MAP_METADATA;
    if(!atv_ram_range(args,ATV_BOOTARGS_BYTES))return ATV_DMA_ARGS_RANGE;
    if(info->kernel_addr!=0x100000u)return ATV_DMA_KERNEL_BASE;
    if(!atv_ram_range(info->kernel_addr,info->kernel_bytes))return ATV_DMA_KERNEL_RANGE;
    if(end<=info->kernel_addr||end>info->kernel_addr+info->kernel_bytes)
        return ATV_DMA_IMAGE_EXTENT;
    if(!atv_ram_range(dma,bytes)||dma<info->kernel_addr||dma+bytes>end||(dma&4095u))
        return ATV_DMA_POOL_RANGE;
    /* Apple EFI's kernel_bytes includes trailing boot arguments, maps,
     * device tree and firmware allocations. Only the linked, file-backed
     * image is ours; the reported extent remains an upper bound. */
    uint32_t lo=info->kernel_addr,n=end-lo;
    if(overlaps(lo,n,args,ATV_BOOTARGS_BYTES))return ATV_DMA_ARGS_OVERLAP;
    if(overlaps(lo,n,info->map_addr,info->map_bytes))return ATV_DMA_MAP_OVERLAP;
    if(info->tree_addr||info->tree_bytes) {
        if(!atv_ram_range(info->tree_addr,info->tree_bytes))return ATV_DMA_TREE_RANGE;
        if(overlaps(lo,n,info->tree_addr,info->tree_bytes))return ATV_DMA_TREE_OVERLAP;
    }
    if(info->system_table && info->system_table<ATV_RAM_LIMIT &&
       overlaps(lo,n,info->system_table,1))return ATV_DMA_SYSTEM_OVERLAP;
    unsigned count=info->map_bytes/info->map_stride;
    if(!count||count>128)return ATV_DMA_MAP_COUNT;
    struct {uint64_t lo,hi;uint32_t type;uint64_t attr;} ranges[128];
    for(unsigned i=0;i<count;++i){
        const uint8_t *p=map+i*info->map_stride;
        uint64_t start=wide(p+8),pages=wide(p+24);
        if(!pages||(start&4095u)||pages>(UINT64_MAX>>12)||start>UINT64_MAX-(pages<<12))
            return ATV_DMA_DESCRIPTOR;
        ranges[i].lo=start;ranges[i].hi=start+(pages<<12);
        ranges[i].type=word(p);ranges[i].attr=wide(p+32);
        /* Apple EFI overlays runtime descriptors on the conventional
         * map outside our executable. Do not allocate or reclaim those
         * ranges. For this image-only DMA proof, reject any intersection
         * of two descriptors with the linked image, not remote overlaps.
         * Still validate the structure of every descriptor above. */
        for(unsigned j=0;j<i;++j) {
            uint64_t a=start>ranges[j].lo?start:ranges[j].lo;
            uint64_t b=ranges[i].hi<ranges[j].hi?ranges[i].hi:ranges[j].hi;
            if(a<lo)a=lo;
            if(b>end)b=end;
            if(a<b)return ATV_DMA_MAP_OVERLAP_DESC;
        }
    }
    uint64_t cursor=lo,hi=(uint64_t)lo+n;
    while(cursor<hi){
        unsigned i=0;
        while(i<count&&!(ranges[i].lo<=cursor&&cursor<ranges[i].hi))++i;
        if(i==count)return ATV_DMA_MAP_HOLE;
        if(ranges[i].attr>>63)return ATV_DMA_MAP_RUNTIME;
        if(ranges[i].type!=1&&ranges[i].type!=2)return ATV_DMA_MAP_TYPE;
        cursor=ranges[i].hi;
    }
    return ATV_DMA_OK;
}
enum atv_dma_result atv_dma_check(const struct atv_boot_info *info,
    uint32_t args,uint32_t end,uint32_t dma,uint32_t bytes)
{
    if(!atv_map_metadata_valid(info))return ATV_DMA_MAP_METADATA;
    return atv_dma_check_map(info,args,end,dma,bytes,
        (const uint8_t*)(uintptr_t)info->map_addr,info->map_bytes);
}
int atv_dma_owned(const struct atv_boot_info *info,uint32_t args,uint32_t end,
                  uint32_t dma,uint32_t bytes)
{
    return atv_dma_check(info,args,end,dma,bytes)==ATV_DMA_OK;
}
const char *atv_dma_reason(enum atv_dma_result result)
{
    switch(result) {
    case ATV_DMA_OK:return "OK";
    case ATV_DMA_MAP_METADATA:return "MAP METADATA";
    case ATV_DMA_ARGS_RANGE:return "BOOT ARGS RANGE";
    case ATV_DMA_KERNEL_BASE:return "KERNEL BASE";
    case ATV_DMA_KERNEL_RANGE:return "KERNEL RANGE";
    case ATV_DMA_IMAGE_EXTENT:return "IMAGE EXTENT";
    case ATV_DMA_POOL_RANGE:return "DMA POOL RANGE";
    case ATV_DMA_ARGS_OVERLAP:return "BOOT ARGS OVERLAP";
    case ATV_DMA_MAP_OVERLAP:return "MAP OVERLAP IMAGE";
    case ATV_DMA_TREE_RANGE:return "DEVICE TREE RANGE";
    case ATV_DMA_TREE_OVERLAP:return "DEVICE TREE OVERLAP";
    case ATV_DMA_SYSTEM_OVERLAP:return "SYSTEM TABLE OVERLAP";
    case ATV_DMA_MAP_COUNT:return "MAP COUNT";
    case ATV_DMA_DESCRIPTOR:return "INVALID DESCRIPTOR";
    case ATV_DMA_MAP_OVERLAP_DESC:return "DESCRIPTOR OVERLAP";
    case ATV_DMA_MAP_HOLE:return "IMAGE MAP HOLE";
    case ATV_DMA_MAP_TYPE:return "IMAGE MAP TYPE";
    case ATV_DMA_MAP_RUNTIME:return "IMAGE MAP RUNTIME";
    case ATV_DMA_CPU_MODE:return "CPU MODE";
    default:return "UNKNOWN";
    }
}
