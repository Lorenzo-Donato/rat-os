/* What "configure" finds out about Windows on x86-64. See ../../../README.md. */
#ifndef JEMALLOC_INTERNAL_DEFS_H_
#define JEMALLOC_INTERNAL_DEFS_H_
#define JEMALLOC_PREFIX "je_"
#define JEMALLOC_CPREFIX "JE_"
#define JEMALLOC_PRIVATE_NAMESPACE noje_
#define HAVE_CPU_SPINWAIT 1
#define LG_VADDR 48
#ifdef _MSC_VER
#define CPU_SPINWAIT _mm_pause()
#define JEMALLOC_TLS_MODEL
#define JEMALLOC_INTERNAL_UNREACHABLE abort
#define JEMALLOC_INTERNAL_FFSLL ffsll
#define JEMALLOC_INTERNAL_FFSL ffsl
#define JEMALLOC_INTERNAL_FFS ffs
#else /* MinGW */
#define CPU_SPINWAIT __asm__ volatile("pause")
#define JEMALLOC_C11_ATOMICS
#define JEMALLOC_GCC_ATOMIC_ATOMICS
#define JEMALLOC_GCC_U8_ATOMIC_ATOMICS
#define JEMALLOC_GCC_SYNC_ATOMICS
#define JEMALLOC_GCC_U8_SYNC_ATOMICS
#define JEMALLOC_HAVE_BUILTIN_CLZ
#define JEMALLOC_HAVE_CLOCK_MONOTONIC
#define JEMALLOC_HAVE_CLOCK_REALTIME
#define JEMALLOC_TLS_MODEL __attribute__((tls_model("initial-exec")))
#define JEMALLOC_INTERNAL_UNREACHABLE __builtin_unreachable
#define JEMALLOC_INTERNAL_FFSLL __builtin_ffsll
#define JEMALLOC_INTERNAL_FFSL __builtin_ffsl
#define JEMALLOC_INTERNAL_FFS __builtin_ffs
#define JEMALLOC_INTERNAL_POPCOUNTL __builtin_popcountl
#define JEMALLOC_INTERNAL_POPCOUNT __builtin_popcount
#define JEMALLOC_HAS_RESTRICT
#endif
#define JEMALLOC_STATS
#define JEMALLOC_FILL
#define LG_PAGE 12
#define LG_HUGEPAGE 21
#define JEMALLOC_RETAIN
#define JEMALLOC_CACHE_OBLIVIOUS
#define LG_SIZEOF_INT 2
#define LG_SIZEOF_LONG 2
#define LG_SIZEOF_LONG_LONG 3
#define LG_SIZEOF_INTMAX_T 3
#define JEMALLOC_EXPORT
#define JEMALLOC_CONFIG_MALLOC_CONF ""
#define JEMALLOC_ZERO_REALLOC_DEFAULT_FREE
#include "jemalloc/internal/jemalloc_internal_overrides.h"
#endif
