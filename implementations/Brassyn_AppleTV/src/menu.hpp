// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "adapters.hpp"
extern "C" {
#include "console.h"
}

namespace hbboot {
enum class Key { up, down, left, right, enter, escape, step, reset, play };
enum class Page { menu, details, diagnostics };
// Keep the existing catalog target IDs; rows are not catalog slots.
enum class Target : unsigned { mellivora = 0, brassyn = 3 };
constexpr bool boot_target(unsigned i) { return i == unsigned(Target::mellivora) || i == unsigned(Target::brassyn); }
struct State { unsigned selected = 0; Page page = Page::menu; unsigned mx{},my{},buttons{}; bool pointer{}; };
struct InputStatus {
    unsigned controllers{}, keyboards{}, mice{}, receivers{};
    bool dma_safe{};
    unsigned hubs{};
    unsigned storage_count{};
    adapters::Inspection storage{};
    bool handoff_research{};
    bool resident_ready{},resident_failed{};
    bool internal_catalog{},persistent_g3{};
};
struct Entry { const char* title; const char* summary; const char* detail; };
const Entry& entry(Target target);
bool key(State& state, Key event);
// True for a fresh click on the explicit resident boot confirmation.
bool mouse(State& state, unsigned event, unsigned width, unsigned height);
bool render(const State& state, const atv_boot_info& boot,
            volatile uint32_t* pixels, size_t capacity,
            const InputStatus* usb = nullptr);
// Incremental repaint against the previously rendered state.
bool update(const State& previous, const State& state, const atv_boot_info& boot,
            volatile uint32_t* pixels, size_t capacity,
            const InputStatus* usb, bool status_changed);
}
