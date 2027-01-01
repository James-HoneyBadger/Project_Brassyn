// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "native.hpp"
namespace hbboot::internal {
void open();
bool available();
bool load_g3(uint8_t*,uint32_t,uint8_t*,uint32_t,uint32_t&,uint32_t&);
adapters::Inspection inspection();
bool prepare(const atv_boot_info&,uint32_t,unsigned,native::Prepared&);
}
