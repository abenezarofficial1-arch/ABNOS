/*
 * ABN OS - x86_64 GDT.
 *
 * In long mode the segment base and limit fields are ignored for code and
 * data segments; only the type/DPL/L bits matter. The table layout is fixed
 * by include/arch/x86_64/gdt.h so selectors never change between versions.
 *
 * Slot 5 (0x28) is reserved for the 16-byte TSS descriptor a future version
 * will need for ring-3 transitions and IST stacks; v0 leaves it null and
 * does not execute ltr.
 */
#include <arch/x86_64/gdt.h>
#include <kernel/string.h>

#define GDT_ENTRY_COUNT 7 /* null, kcode, kdata, udata, ucode, tss (2 slots) */

/* Access byte bits (AMD64 manual vol. 2, 4.8). */
#define GDT_ACCESS_PRESENT    0x80
#define GDT_ACCESS_DPL_RING3  0x60
#define GDT_ACCESS_DESCRIPTOR 0x10 /* code/data rather than system */
#define GDT_ACCESS_EXECUTABLE 0x08
#define GDT_ACCESS_READ_WRITE 0x02

/* Flags nibble (high 4 bits of the granularity byte). */
#define GDT_FLAG_GRANULARITY_4K 0x80
#define GDT_FLAG_LONG_MODE      0x20

typedef struct __attribute__((packed)) {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_middle;
    uint8_t access;
    uint8_t limit_high_and_flags;
    uint8_t base_high;
} gdt_entry_t;

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} gdt_pointer_t;

static gdt_entry_t g_gdt[GDT_ENTRY_COUNT];
static gdt_pointer_t g_gdt_pointer;
static bool g_ready;

static void set_entry(size_t index, uint8_t access, uint8_t flags)
{
    gdt_entry_t *entry = &g_gdt[index];

    /* Base and limit are ignored in long mode, but firmware and some
     * hypervisors expect a sane encoding, so use a flat 4 GiB descriptor. */
    entry->limit_low = 0xFFFF;
    entry->base_low = 0;
    entry->base_middle = 0;
    entry->access = access;
    entry->limit_high_and_flags = (uint8_t)(0x0F | flags);
    entry->base_high = 0;
}

/*
 * Loads the new GDT and reloads every segment register. CS cannot be
 * assigned directly, so it is reloaded through a far return.
 */
static void gdt_load(const gdt_pointer_t *pointer)
{
    __asm__ volatile(
        "lgdt %0\n"
        "pushq %1\n"
        "leaq 1f(%%rip), %%rax\n"
        "pushq %%rax\n"
        "lretq\n"
        "1:\n"
        "mov %2, %%ax\n"
        "mov %%ax, %%ds\n"
        "mov %%ax, %%es\n"
        "mov %%ax, %%ss\n"
        "mov %%ax, %%fs\n"
        "mov %%ax, %%gs\n"
        :
        : "m"(*pointer),
          "i"((uint64_t)ABN_GDT_KERNEL_CODE_SELECTOR),
          "i"((uint16_t)ABN_GDT_KERNEL_DATA_SELECTOR)
        : "rax", "memory");
}

abn_status_t abn_gdt_initialize(void)
{
    abn_memset(g_gdt, 0, sizeof(g_gdt));

    /* 0x00 null descriptor is already zeroed. */
    set_entry(1, GDT_ACCESS_PRESENT | GDT_ACCESS_DESCRIPTOR | GDT_ACCESS_EXECUTABLE |
                     GDT_ACCESS_READ_WRITE,
              GDT_FLAG_GRANULARITY_4K | GDT_FLAG_LONG_MODE); /* 0x08 kernel code */
    set_entry(2, GDT_ACCESS_PRESENT | GDT_ACCESS_DESCRIPTOR | GDT_ACCESS_READ_WRITE,
              GDT_FLAG_GRANULARITY_4K);                      /* 0x10 kernel data */
    set_entry(3, GDT_ACCESS_PRESENT | GDT_ACCESS_DPL_RING3 | GDT_ACCESS_DESCRIPTOR |
                     GDT_ACCESS_READ_WRITE,
              GDT_FLAG_GRANULARITY_4K);                      /* 0x18 user data (future) */
    set_entry(4, GDT_ACCESS_PRESENT | GDT_ACCESS_DPL_RING3 | GDT_ACCESS_DESCRIPTOR |
                     GDT_ACCESS_EXECUTABLE | GDT_ACCESS_READ_WRITE,
              GDT_FLAG_GRANULARITY_4K | GDT_FLAG_LONG_MODE); /* 0x20 user code (future) */
    /* Entries 5 and 6 stay null: reserved for the future 16-byte TSS. */

    g_gdt_pointer.limit = (uint16_t)(sizeof(g_gdt) - 1);
    g_gdt_pointer.base = (uint64_t)(uintptr_t)&g_gdt[0];

    gdt_load(&g_gdt_pointer);

    /* Verify the CPU accepted the table we asked for. */
    gdt_pointer_t readback;
    __asm__ volatile("sgdt %0" : "=m"(readback));
    if (readback.base != g_gdt_pointer.base || readback.limit != g_gdt_pointer.limit) {
        return ABN_ERROR;
    }

    g_ready = true;
    return ABN_OK;
}

bool abn_gdt_is_ready(void)
{
    return g_ready;
}
