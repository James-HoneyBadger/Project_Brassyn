/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ATV_BOOTARGS_H
#define ATV_BOOTARGS_H
#include <stddef.h>
#include <stdint.h>

#define ATV_RAM_LIMIT 0x10000000u
#define ATV_BOOTARGS_MIN 1097u
#define ATV_BOOTARGS_BYTES 1128u

struct atv_video {
    uint32_t base, display, pitch, width, height, depth;
};

struct atv_boot_info {
    uint16_t revision, version;
    uint32_t map_addr, map_bytes, map_stride, map_version;
    struct atv_video video;
    uint32_t kernel_addr, kernel_bytes;
    uint32_t tree_addr, tree_bytes, system_table;
};

int atv_ram_range(uint32_t addr, uint32_t size);
int atv_decode_bootargs(const uint8_t *raw, size_t size, struct atv_boot_info *out);
int atv_video_span(const struct atv_video *video, uint32_t *size);
int atv_map_metadata_valid(const struct atv_boot_info *info);
enum atv_dma_result {
    ATV_DMA_OK, ATV_DMA_MAP_METADATA, ATV_DMA_ARGS_RANGE, ATV_DMA_KERNEL_BASE,
    ATV_DMA_KERNEL_RANGE, ATV_DMA_IMAGE_EXTENT, ATV_DMA_POOL_RANGE,
    ATV_DMA_ARGS_OVERLAP, ATV_DMA_MAP_OVERLAP, ATV_DMA_TREE_RANGE,
    ATV_DMA_TREE_OVERLAP, ATV_DMA_SYSTEM_OVERLAP, ATV_DMA_MAP_COUNT,
    ATV_DMA_DESCRIPTOR, ATV_DMA_MAP_OVERLAP_DESC, ATV_DMA_MAP_HOLE,
    ATV_DMA_MAP_TYPE, ATV_DMA_MAP_RUNTIME, ATV_DMA_CPU_MODE
};
struct atv_dma_report {
    uint32_t pool, bytes, image_end, cr0;
    enum atv_dma_result result;
};
enum atv_dma_result atv_dma_check_map(const struct atv_boot_info *info,
    uint32_t args, uint32_t end, uint32_t dma, uint32_t bytes,
    const uint8_t *map, size_t map_size);
enum atv_dma_result atv_dma_check(const struct atv_boot_info *info,
    uint32_t args, uint32_t end, uint32_t dma, uint32_t bytes);
const char *atv_dma_reason(enum atv_dma_result result);
int atv_dma_owned(const struct atv_boot_info *info,uint32_t args,uint32_t end,
                  uint32_t dma,uint32_t bytes);
#endif
