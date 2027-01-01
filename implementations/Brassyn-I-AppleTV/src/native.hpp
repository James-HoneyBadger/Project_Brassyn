// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "menu.hpp"
#include "payload.hpp"
namespace hbboot::native {
struct Prepared { uint32_t base{},bytes{},archive{},archive_bytes{}; };
// Only this QEMU research variant is permitted to stage/execute.
bool prepare(const atv_boot_info& info,uint32_t args,unsigned target,
             const payload::Record& record,adapters::Read read,void* context,Prepared& out,payload::ReadBlocks burst=nullptr);
[[noreturn]] void launch(unsigned target,const atv_boot_info& info,uint32_t args,const Prepared& p);
}
