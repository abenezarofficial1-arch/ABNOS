/*
 * ABN OS - memory subsystem interfaces.
 *
 * v0 implements the physical layer only: the bootloader memory map is parsed
 * into a bitmap frame allocator. Virtual memory (page table management) is
 * NOT implemented in v0; the kernel runs on the page tables the bootloader
 * set up. See docs/memory.md.
 */
#ifndef KERNEL_MEMORY_H
#define KERNEL_MEMORY_H

#include <abn/status.h>
#include <abn/types.h>

struct limine_memmap_response;

typedef struct {
    uint64_t total_bytes;     /* sum of every memory map region */
    uint64_t usable_bytes;    /* regions the kernel may allocate from */
    uint64_t reserved_bytes;  /* everything not usable */
    uint64_t usable_frames;
    uint64_t free_frames;
    uint64_t used_frames;
    uint64_t region_count;
} abn_memory_stats_t;

/* Higher half direct map base, provided by the bootloader. */
void abn_memory_set_hhdm_offset(uint64_t offset);
uint64_t abn_memory_hhdm_offset(void);

/* Translate a physical address into a kernel-usable virtual address. */
void *abn_phys_to_virt(abn_phys_addr_t phys);
abn_phys_addr_t abn_virt_to_phys(void *virt);

abn_status_t abn_memory_initialize(const struct limine_memmap_response *memmap);
const abn_memory_stats_t *abn_memory_stats(void);

/* Physical frame allocator (4 KiB frames). */
abn_status_t abn_pmm_alloc_frame(abn_phys_addr_t *out_frame);
abn_status_t abn_pmm_free_frame(abn_phys_addr_t frame);
bool abn_pmm_is_ready(void);

#endif /* KERNEL_MEMORY_H */
