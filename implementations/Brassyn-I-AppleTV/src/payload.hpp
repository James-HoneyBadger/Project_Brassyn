// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "adapters.hpp"
namespace hbboot::payload {
struct Extent { uint32_t lba{},bytes{};uint8_t sha[32]{}; };
struct Record { Extent image{},archive{};bool present{}; };
struct Catalog { Record targets[4]{};uint8_t digest[32]{}; };
void sha256(const uint8_t* data,uint32_t bytes,uint8_t (&digest)[32]);
bool equal(const uint8_t* a,const uint8_t* b,uint32_t size);
bool catalog(const uint8_t (&sector)[512],uint32_t sectors,Catalog& out);
// Read exact byte lengths to prevalidated scratch. Check SHA-256 on the
// very bytes staged, never execute a second unverified read.
using ReadBlocks=bool (*)(void* context,uint32_t lba,unsigned count,uint8_t* destination,unsigned capacity);
bool stage(adapters::Read read,void* context,const Extent& extent,uint8_t* dst,uint32_t capacity,ReadBlocks burst=nullptr);
bool archive_matches(const uint8_t* kernel,uint32_t kernel_size,
                     const uint8_t* archive,uint32_t archive_size);
bool candidate(unsigned target,const Record& record,const uint8_t* image,const uint8_t* archive);
}
