// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "adapters.hpp"
namespace hbboot::physical {
void open();
adapters::Inspection inspection();
bool load_g3(uint8_t*,uint32_t,uint8_t*,uint32_t,uint32_t&,uint32_t&);
}
