/*
 * ABN OS - centralized build/runtime configuration.
 *
 * ABN_DEBUG and ABN_BUILD_TYPE_STRING are supplied by the build system
 * (see Makefile: BUILD_TYPE=debug|release); defaults live here so that the
 * kernel still compiles when built by hand.
 */
#ifndef ABN_CONFIG_H
#define ABN_CONFIG_H

#ifndef ABN_ARCH_X86_64
#define ABN_ARCH_X86_64 1
#endif

#define ABN_ARCH_STRING "x86_64"

#ifndef ABN_DEBUG
#define ABN_DEBUG 1
#endif

#ifndef ABN_BUILD_TYPE_STRING
#define ABN_BUILD_TYPE_STRING "debug"
#endif

/* Subsystem toggles. Both outputs are independent log sinks. */
#define ABN_CONFIG_SERIAL      1
#define ABN_CONFIG_FRAMEBUFFER 1

/* Physical memory manager granularity. */
#define ABN_PAGE_SIZE 4096ULL

/* Timer tick rate in Hz used by the PIT. */
#define ABN_TIMER_HZ 100

#endif /* ABN_CONFIG_H */
