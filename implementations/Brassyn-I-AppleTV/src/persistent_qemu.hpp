// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ata_pio.hpp"
#include "gpt_slice.hpp"
namespace hbboot::persistent {
bool setup();
extern "C" unsigned disk_transfer(uint32_t lba,uint32_t count,uint8_t* buf,uint32_t write);
}
