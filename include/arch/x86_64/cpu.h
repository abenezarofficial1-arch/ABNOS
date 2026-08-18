/*
 * ABN OS - x86_64 CPU control helpers.
 */
#ifndef ARCH_X86_64_CPU_H
#define ARCH_X86_64_CPU_H

#include <abn/types.h>

static inline void abn_cpu_cli(void) { __asm__ volatile("cli"); }
static inline void abn_cpu_sti(void) { __asm__ volatile("sti"); }
static inline void abn_cpu_hlt(void) { __asm__ volatile("hlt"); }

static inline uint64_t abn_cpu_read_cr0(void)
{
    uint64_t value;
    __asm__ volatile("mov %%cr0, %0" : "=r"(value));
    return value;
}

static inline uint64_t abn_cpu_read_cr2(void)
{
    uint64_t value;
    __asm__ volatile("mov %%cr2, %0" : "=r"(value));
    return value;
}

static inline uint64_t abn_cpu_read_cr3(void)
{
    uint64_t value;
    __asm__ volatile("mov %%cr3, %0" : "=r"(value));
    return value;
}

static inline uint64_t abn_cpu_read_cr4(void)
{
    uint64_t value;
    __asm__ volatile("mov %%cr4, %0" : "=r"(value));
    return value;
}

static inline uint64_t abn_cpu_read_rflags(void)
{
    uint64_t value;
    __asm__ volatile("pushfq; pop %0" : "=r"(value));
    return value;
}

#define ABN_RFLAGS_IF (1ULL << 9)

static inline bool abn_cpu_interrupts_enabled(void)
{
    return (abn_cpu_read_rflags() & ABN_RFLAGS_IF) != 0;
}

/* Vendor string from CPUID leaf 0; buffer must hold 13 bytes. */
void abn_cpu_vendor_string(char out[13]);

#endif /* ARCH_X86_64_CPU_H */
