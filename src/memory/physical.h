/*
 * ABN OS - physical memory manager, internal interface.
 *
 * Only the memory subsystem itself initializes the frame allocator; the rest
 * of the kernel uses the allocation API in include/kernel/memory.h.
 */
#ifndef ABN_MEMORY_PHYSICAL_H
#define ABN_MEMORY_PHYSICAL_H

#include <abn/status.h>
#include <abn/types.h>

struct limine_memmap_response;

abn_status_t abn_pmm_initialize(const struct limine_memmap_response *memmap,
                                uint64_t highest_usable_address,
                                uint64_t usable_bytes);

uint64_t abn_pmm_total_frames(void);
uint64_t abn_pmm_free_frames(void);
uint64_t abn_pmm_used_frames(void);

#endif /* ABN_MEMORY_PHYSICAL_H */
