// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
namespace hbboot::partition {
struct Slice {
    uint32_t first{}, sectors{}, capacity{};
    bool valid() const {
        return first >= 34 && capacity >= 68 && sectors &&
               first < capacity-33 && sectors <= capacity-33-first;
    }
    bool translate(uint32_t relative, uint32_t count, uint32_t& absolute) const {
        if (!valid() || !count || relative >= sectors || count > sectors-relative)
            return false;
        absolute = first + relative;
        return true;
    }
};
// A transport receives absolute LBAs only after the selected partition's
// full range has been checked. This does not authorize hardware writes.
using Transfer = bool (*)(void*, uint32_t, uint32_t, uint8_t*);
inline bool transfer(const Slice& slice, uint32_t relative, uint32_t count,
                     uint8_t* buffer, uint32_t bytes, Transfer io, void* ctx) {
    uint32_t absolute;
    return io && buffer && count <= bytes/512 &&
           slice.translate(relative,count,absolute) &&
           io(ctx,absolute,count,buffer);
}
}
