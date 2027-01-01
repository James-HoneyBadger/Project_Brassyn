/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ATV_RESIDENT_H
#define ATV_RESIDENT_H
#include "plan.h"
#define ATV_G3_KERNEL 0x04000000u
#define ATV_G3_BOOTINFO 0x046f0000u
#define ATV_G3_ARCHIVE 0x04700000u
#define ATV_G3_ROOT_MIN 0x05300000u
#define ATV_G3_ROOT_BYTES 0x02000000u
#define ATV_G3_SCRATCH_BYTES 0x10000u
/* Read-only, conservative overlay-aware planner for a resident loader.
 * All lower memory remains reserved, including the original USB DMA image. */
enum atv_plan_result atv_plan_resident(const struct atv_boot_info *info,
    uint32_t args, uint32_t image_end, const uint8_t *map, size_t map_size,
    struct atv_plan *out);
#endif
