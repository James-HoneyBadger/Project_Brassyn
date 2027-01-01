#pragma once
/* GCC builtins for the handful of C11 operations used by the isolated NE2000 model. */
#define memory_order_relaxed __ATOMIC_RELAXED
#define memory_order_acquire __ATOMIC_ACQUIRE
#define memory_order_release __ATOMIC_RELEASE
#define atomic_init(p,v) __atomic_store_n((p),(v),__ATOMIC_RELAXED)
#define atomic_load_explicit(p,o) __atomic_load_n((p),(o))
#define atomic_store_explicit(p,v,o) __atomic_store_n((p),(v),(o))
#define atomic_fetch_or_explicit(p,v,o) __atomic_fetch_or((p),(v),(o))
#define atomic_fetch_and_explicit(p,v,o) __atomic_fetch_and((p),(v),(o))
