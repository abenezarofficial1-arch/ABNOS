/*
 * ABN OS - x86_64 IDT.
 *
 * All 256 gates are filled: vectors 0..31 with the CPU exception stubs,
 * 32..47 with the IRQ stubs and the rest with a catch-all stub, so an
 * unexpected vector produces a diagnostic instead of a triple fault.
 */
#include <arch/x86_64/gdt.h>
#include <arch/x86_64/idt.h>
#include <kernel/string.h>

typedef struct __attribute__((packed)) {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;          /* interrupt stack table index; 0 = legacy stack */
    uint8_t type_and_attr;
    uint16_t offset_middle;
    uint32_t offset_high;
    uint32_t reserved;
} idt_entry_t;

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} idt_pointer_t;

static idt_entry_t g_idt[ABN_IDT_ENTRY_COUNT];
static idt_pointer_t g_idt_pointer;
static bool g_ready;

/* Stub table generated in boot/isr.asm; one entry per vector. */
extern void (*const abn_isr_stub_table[ABN_IDT_ENTRY_COUNT])(void);

void abn_idt_set_gate(uint8_t vector, void (*handler)(void), uint8_t type, uint8_t dpl)
{
    uint64_t address = (uint64_t)(uintptr_t)handler;
    idt_entry_t *entry = &g_idt[vector];

    entry->offset_low = (uint16_t)(address & 0xFFFF);
    entry->selector = ABN_GDT_KERNEL_CODE_SELECTOR;
    entry->ist = 0;
    entry->type_and_attr = (uint8_t)(0x80 | ((dpl & 0x3) << 5) | (type & 0x0F));
    entry->offset_middle = (uint16_t)((address >> 16) & 0xFFFF);
    entry->offset_high = (uint32_t)(address >> 32);
    entry->reserved = 0;
}

abn_status_t abn_idt_initialize(void)
{
    abn_memset(g_idt, 0, sizeof(g_idt));

    for (size_t vector = 0; vector < ABN_IDT_ENTRY_COUNT; vector++) {
        abn_idt_set_gate((uint8_t)vector, abn_isr_stub_table[vector],
                         ABN_IDT_TYPE_INTERRUPT_GATE, 0);
    }

    g_idt_pointer.limit = (uint16_t)(sizeof(g_idt) - 1);
    g_idt_pointer.base = (uint64_t)(uintptr_t)&g_idt[0];
    __asm__ volatile("lidt %0" : : "m"(g_idt_pointer));

    idt_pointer_t readback;
    __asm__ volatile("sidt %0" : "=m"(readback));
    if (readback.base != g_idt_pointer.base || readback.limit != g_idt_pointer.limit) {
        return ABN_ERROR;
    }

    g_ready = true;
    return ABN_OK;
}

bool abn_idt_is_ready(void)
{
    return g_ready;
}
