/*
 * ABN OS - memory subsystem entry point.
 *
 * Parses the bootloader memory map, records statistics and brings up the
 * physical frame allocator. v0 keeps running on the page tables provided by
 * the bootloader; ABN OS does not manage virtual memory yet (docs/memory.md).
 */
#include "physical.h"

#include <abn/config.h>
#include <kernel/log.h>
#include <kernel/memory.h>
#include <kernel/string.h>
#include <limine.h>

static uint64_t g_hhdm_offset;
static abn_memory_stats_t g_stats;

void abn_memory_set_hhdm_offset(uint64_t offset) { g_hhdm_offset = offset; }
uint64_t abn_memory_hhdm_offset(void) { return g_hhdm_offset; }

void *abn_phys_to_virt(abn_phys_addr_t phys)
{
    return (void *)(uintptr_t)(phys + g_hhdm_offset);
}

abn_phys_addr_t abn_virt_to_phys(void *virt)
{
    return (abn_phys_addr_t)(uintptr_t)virt - g_hhdm_offset;
}

static const char *memmap_type_name(uint64_t type)
{
    switch (type) {
    case LIMINE_MEMMAP_USABLE:                 return "usable";
    case LIMINE_MEMMAP_RESERVED:               return "reserved";
    case LIMINE_MEMMAP_ACPI_RECLAIMABLE:       return "acpi-reclaimable";
    case LIMINE_MEMMAP_ACPI_NVS:               return "acpi-nvs";
    case LIMINE_MEMMAP_BAD_MEMORY:             return "bad";
    case LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE: return "bootloader-reclaimable";
    case LIMINE_MEMMAP_KERNEL_AND_MODULES:     return "kernel-and-modules";
    case LIMINE_MEMMAP_FRAMEBUFFER:            return "framebuffer";
    default:                                   return "unknown";
    }
}

abn_status_t abn_memory_initialize(const struct limine_memmap_response *memmap)
{
    if (memmap == NULL || memmap->entry_count == 0) {
        return ABN_INVALID_ARGUMENT;
    }

    uint64_t highest_usable_address = 0;

    g_stats.region_count = memmap->entry_count;
    g_stats.total_bytes = 0;
    g_stats.usable_bytes = 0;
    g_stats.reserved_bytes = 0;

    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        const struct limine_memmap_entry *entry = memmap->entries[i];

        g_stats.total_bytes += entry->length;
        if (entry->type == LIMINE_MEMMAP_USABLE) {
            g_stats.usable_bytes += entry->length;
            if (entry->base + entry->length > highest_usable_address) {
                highest_usable_address = entry->base + entry->length;
            }
        } else {
            g_stats.reserved_bytes += entry->length;
        }

        if (ABN_DEBUG) {
            char buffer[24];
            abn_log_raw("[DEBUG] memmap ");
            abn_utoa_dec(i, buffer, sizeof(buffer));
            abn_log_raw(buffer);
            abn_log_raw(": base=0x");
            abn_utoa_hex(entry->base, buffer, sizeof(buffer), 8);
            abn_log_raw(buffer);
            abn_log_raw(" length=0x");
            abn_utoa_hex(entry->length, buffer, sizeof(buffer), 8);
            abn_log_raw(buffer);
            abn_log_raw(" type=");
            abn_log_raw(memmap_type_name(entry->type));
            abn_log_raw("\n");
        }
    }

    if (highest_usable_address == 0) {
        return ABN_ERROR;
    }

    abn_status_t status = abn_pmm_initialize(memmap, highest_usable_address,
                                             g_stats.usable_bytes);
    if (status != ABN_OK) {
        return status;
    }

    g_stats.usable_frames = abn_pmm_total_frames();
    g_stats.free_frames = abn_pmm_free_frames();
    g_stats.used_frames = abn_pmm_used_frames();
    return ABN_OK;
}

const abn_memory_stats_t *abn_memory_stats(void)
{
    g_stats.free_frames = abn_pmm_free_frames();
    g_stats.used_frames = abn_pmm_used_frames();
    return &g_stats;
}
