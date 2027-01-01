// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "menu.hpp"
namespace hbboot {
void dma_diagnostics(const atv_boot_info&,uint32_t args,
                     const atv_dma_report&,const atv_dma_report&,
                     volatile uint32_t* pixels,size_t capacity);
}
