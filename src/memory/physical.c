/*
 * ABN OS - physical frame allocator.
 *
 * A flat bitmap covers every 4 KiB frame from 0 up to the highest usable
 * address reported by the bootloader. A set bit means "in use"; frames that
 * are not part of a usable region stay permanently marked as used.
 *
 * The bitmap itself lives inside the first usable region large enough to
 * hold it, and those frames are marked used immediately after the bitmap is
 * populated so it can never hand out its own storage.
 */
#include "physical.h"

#include <abn/config.h>
#include <kernel/log.h>
#include <kernel/memory.h>
#include <kernel/string.h>
#include <limine.h>

#define BITS_PER_BYTE 8

static uint8_t *g_bitmap;          /* HHDM pointer to the bitmap */
static uint64_t g_bitmap_bytes;
static abn_phys_addr_t g_bitmap_phys;
static uint64_t g_total_frames;    /* frames covered by the bitmap */
static uint64_t g_usable_frames;   /* frames that may ever be allocated */
static uint64_t g_free_frames;
static uint64_t g_next_search_index;
static bool g_ready;

static inline void bitmap_set(uint64_t frame_index)
{
    g_bitmap[frame_index / BITS_PER_BYTE] |= (uint8_t)(1u << (frame_index % BITS_PER_BYTE));
}

static inline void bitmap_clear(uint64_t frame_index)
{
    g_bitmap[frame_index / BITS_PER_BYTE] &= (uint8_t)~(1u << (frame_index % BITS_PER_BYTE));
}

static inline bool bitmap_test(uint64_t frame_index)
{
    return (g_bitmap[frame_index / BITS_PER_BYTE] &
            (1u << (frame_index % BITS_PER_BYTE))) != 0;
}

/* Marks every frame fully contained in [base, base+length) as free. */
static void release_region(uint64_t base, uint64_t length)
{
    uint64_t first = (base + ABN_PAGE_SIZE - 1) / ABN_PAGE_SIZE;
    uint64_t last = (base + length) / ABN_PAGE_SIZE;

    for (uint64_t frame = first; frame < last && frame < g_total_frames; frame++) {
        if (bitmap_test(frame)) {
            bitmap_clear(frame);
            g_free_frames++;
        }
    }
}

static void reserve_frames(uint64_t first_frame, uint64_t frame_count)
{
    for (uint64_t frame = first_frame; frame < first_frame + frame_count &&
                                       frame < g_total_frames; frame++) {
        if (!bitmap_test(frame)) {
            bitmap_set(frame);
            if (g_free_frames > 0) {
                g_free_frames--;
            }
        }
    }
}

abn_status_t abn_pmm_initialize(const struct limine_memmap_response *memmap,
                                uint64_t highest_usable_address,
                                uint64_t usable_bytes)
{
    if (memmap == NULL || memmap->entry_count == 0 || highest_usable_address == 0) {
        return ABN_INVALID_ARGUMENT;
    }

    g_total_frames = highest_usable_address / ABN_PAGE_SIZE;
    g_usable_frames = usable_bytes / ABN_PAGE_SIZE;
    g_bitmap_bytes = (g_total_frames + BITS_PER_BYTE - 1) / BITS_PER_BYTE;

    /* Find a usable region that can host the bitmap. Frame 0 is never used,
     * so a region starting at address 0 is only considered from its second
     * frame onwards. */
    bool bitmap_placed = false;
    g_bitmap_phys = 0;
    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        const struct limine_memmap_entry *entry = memmap->entries[i];
        if (entry->type != LIMINE_MEMMAP_USABLE) {
            continue;
        }

        uint64_t candidate = entry->base;
        if (candidate < ABN_PAGE_SIZE) {
            candidate = ABN_PAGE_SIZE;
        }
        candidate = (candidate + ABN_PAGE_SIZE - 1) & ~(ABN_PAGE_SIZE - 1);

        uint64_t region_end = entry->base + entry->length;
        if (candidate >= region_end || region_end - candidate < g_bitmap_bytes) {
            continue;
        }

        g_bitmap_phys = candidate;
        bitmap_placed = true;
        break;
    }
    if (!bitmap_placed) {
        return ABN_OUT_OF_MEMORY;
    }

    g_bitmap = (uint8_t *)abn_phys_to_virt(g_bitmap_phys);

    /* Everything starts as used; usable regions are then released. */
    abn_memset(g_bitmap, 0xFF, g_bitmap_bytes);
    g_free_frames = 0;

    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        const struct limine_memmap_entry *entry = memmap->entries[i];
        if (entry->type == LIMINE_MEMMAP_USABLE) {
            release_region(entry->base, entry->length);
        }
    }

    /* Take back the frames the bitmap occupies. */
    uint64_t bitmap_frames = (g_bitmap_bytes + ABN_PAGE_SIZE - 1) / ABN_PAGE_SIZE;
    reserve_frames(g_bitmap_phys / ABN_PAGE_SIZE, bitmap_frames);

    /* Frame 0 is never handed out: a NULL physical address is used as an
     * error value throughout the kernel. */
    if (g_total_frames > 0 && !bitmap_test(0)) {
        bitmap_set(0);
        g_free_frames--;
    }

    g_next_search_index = 0;
    g_ready = true;
    return ABN_OK;
}

bool abn_pmm_is_ready(void) { return g_ready; }
uint64_t abn_pmm_total_frames(void) { return g_usable_frames; }
uint64_t abn_pmm_free_frames(void) { return g_free_frames; }
uint64_t abn_pmm_used_frames(void)
{
    return (g_usable_frames > g_free_frames) ? g_usable_frames - g_free_frames : 0;
}

abn_status_t abn_pmm_alloc_frame(abn_phys_addr_t *out_frame)
{
    if (!g_ready) {
        return ABN_NOT_READY;
    }
    if (out_frame == NULL) {
        return ABN_INVALID_ARGUMENT;
    }

    /* Rotate the search start so repeated allocations do not rescan the
     * same used prefix every time. */
    for (uint64_t attempt = 0; attempt < g_total_frames; attempt++) {
        uint64_t frame = (g_next_search_index + attempt) % g_total_frames;
        if (!bitmap_test(frame)) {
            bitmap_set(frame);
            g_free_frames--;
            g_next_search_index = (frame + 1) % g_total_frames;
            *out_frame = frame * ABN_PAGE_SIZE;
            return ABN_OK;
        }
    }

    return ABN_OUT_OF_MEMORY;
}

abn_status_t abn_pmm_free_frame(abn_phys_addr_t frame)
{
    if (!g_ready) {
        return ABN_NOT_READY;
    }
    if ((frame % ABN_PAGE_SIZE) != 0) {
        return ABN_INVALID_ARGUMENT;
    }

    uint64_t index = frame / ABN_PAGE_SIZE;
    if (index == 0 || index >= g_total_frames) {
        return ABN_INVALID_ARGUMENT;
    }
    if (!bitmap_test(index)) {
        return ABN_INVALID_ARGUMENT; /* double free */
    }

    bitmap_clear(index);
    g_free_frames++;
    return ABN_OK;
}
