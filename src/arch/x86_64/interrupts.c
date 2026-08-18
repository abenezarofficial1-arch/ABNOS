/*
 * ABN OS - interrupt dispatch.
 *
 * Every vector arrives here through the stubs in boot/isr.asm. The three
 * classes of interrupt are kept apart:
 *   0..31   CPU exceptions  -> diagnostic dump + panic
 *   32..47  hardware IRQs   -> registered driver handler + EOI
 *   others  unexpected      -> logged, ignored
 */
#include <arch/x86_64/cpu.h>
#include <arch/x86_64/idt.h>
#include <arch/x86_64/pic.h>
#include <kernel/interrupts.h>
#include <kernel/log.h>
#include <kernel/panic.h>
#include <kernel/string.h>

#define EXCEPTION_VECTOR_COUNT 32
#define VECTOR_PAGE_FAULT 14

static abn_irq_handler_fn g_irq_handlers[ABN_IRQ_COUNT];
static bool g_ready;
static uint64_t g_spurious_count;

static const char *const g_exception_names[EXCEPTION_VECTOR_COUNT] = {
    "Divide by Zero",
    "Debug",
    "Non-Maskable Interrupt",
    "Breakpoint",
    "Overflow",
    "Bound Range Exceeded",
    "Invalid Opcode",
    "Device Not Available",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Invalid TSS",
    "Segment Not Present",
    "Stack Segment Fault",
    "General Protection Fault",
    "Page Fault",
    "Reserved (15)",
    "x87 Floating Point Exception",
    "Alignment Check",
    "Machine Check",
    "SIMD Floating Point Exception",
    "Virtualization Exception",
    "Control Protection Exception",
    "Reserved (22)",
    "Reserved (23)",
    "Reserved (24)",
    "Reserved (25)",
    "Reserved (26)",
    "Reserved (27)",
    "Hypervisor Injection Exception",
    "VMM Communication Exception",
    "Security Exception",
    "Reserved (31)",
};

abn_status_t abn_interrupts_initialize(void)
{
    abn_status_t status;

    abn_cpu_cli();
    abn_memset(g_irq_handlers, 0, sizeof(g_irq_handlers));

    status = abn_idt_initialize();
    if (status != ABN_OK) {
        return status;
    }

    /* Start with every IRQ line masked; drivers unmask their own line. */
    abn_pic_remap();
    abn_pic_mask_all();

    g_ready = true;
    return ABN_OK;
}

bool abn_interrupts_are_ready(void)
{
    return g_ready;
}

void abn_interrupts_enable(void) { abn_cpu_sti(); }
void abn_interrupts_disable(void) { abn_cpu_cli(); }

abn_status_t abn_irq_register(uint8_t irq_line, abn_irq_handler_fn handler)
{
    if (irq_line >= ABN_IRQ_COUNT || handler == NULL) {
        return ABN_INVALID_ARGUMENT;
    }
    if (!g_ready) {
        return ABN_NOT_READY;
    }

    g_irq_handlers[irq_line] = handler;
    abn_pic_unmask_irq(irq_line);
    return ABN_OK;
}

abn_status_t abn_irq_unregister(uint8_t irq_line)
{
    if (irq_line >= ABN_IRQ_COUNT) {
        return ABN_INVALID_ARGUMENT;
    }
    abn_pic_mask_irq(irq_line);
    g_irq_handlers[irq_line] = NULL;
    return ABN_OK;
}

static void log_register(const char *name, uint64_t value)
{
    char buffer[24];

    abn_log_raw(name);
    abn_log_raw("0x");
    abn_utoa_hex(value, buffer, sizeof(buffer), 16);
    abn_log_raw(buffer);
    abn_log_raw("\n");
}

static void report_exception(const abn_interrupt_frame_t *frame)
{
    char buffer[24];

    abn_log_raw("\n-----------------------------------------------------------------\n");
    abn_log_raw("ABN OS EXCEPTION\n\n");
    abn_log_raw("Exception: ");
    abn_log_raw(g_exception_names[frame->vector]);
    abn_log_raw("\nVector:    ");
    abn_utoa_dec(frame->vector, buffer, sizeof(buffer));
    abn_log_raw(buffer);
    abn_log_raw("\n\n");

    log_register("Error code: ", frame->error_code);
    log_register("RIP:        ", frame->rip);
    log_register("CS:         ", frame->cs);
    log_register("RFLAGS:     ", frame->rflags);
    log_register("RSP:        ", frame->rsp);
    log_register("SS:         ", frame->ss);
    log_register("RAX:        ", frame->rax);
    log_register("RBX:        ", frame->rbx);
    log_register("RCX:        ", frame->rcx);
    log_register("RDX:        ", frame->rdx);
    log_register("RSI:        ", frame->rsi);
    log_register("RDI:        ", frame->rdi);
    log_register("RBP:        ", frame->rbp);
    log_register("CR0:        ", abn_cpu_read_cr0());
    log_register("CR2:        ", abn_cpu_read_cr2());
    log_register("CR3:        ", abn_cpu_read_cr3());
    log_register("CR4:        ", abn_cpu_read_cr4());

    if (frame->vector == VECTOR_PAGE_FAULT) {
        abn_log_raw("\nPage fault details: ");
        abn_log_raw((frame->error_code & 0x1) ? "protection violation" : "non-present page");
        abn_log_raw((frame->error_code & 0x2) ? ", write" : ", read");
        abn_log_raw((frame->error_code & 0x4) ? ", user mode" : ", supervisor mode");
        abn_log_raw((frame->error_code & 0x10) ? ", instruction fetch" : "");
        abn_log_raw("\n");
    }
    abn_log_raw("-----------------------------------------------------------------\n");
}

/* Called from abn_isr_common in boot/isr.asm. */
void abn_interrupt_dispatch(abn_interrupt_frame_t *frame)
{
    if (frame->vector < EXCEPTION_VECTOR_COUNT) {
        report_exception(frame);
        abn_panic("Unhandled CPU exception");
    }

    if (frame->vector >= ABN_PIC_IRQ_BASE_VECTOR &&
        frame->vector < ABN_PIC_IRQ_BASE_VECTOR + ABN_IRQ_COUNT) {
        uint8_t irq_line = (uint8_t)(frame->vector - ABN_PIC_IRQ_BASE_VECTOR);
        abn_irq_handler_fn handler = g_irq_handlers[irq_line];

        if (handler != NULL) {
            handler(frame);
        } else {
            g_spurious_count++;
        }
        abn_pic_send_eoi(irq_line);
        return;
    }

    g_spurious_count++;
    abn_log_info_dec("Unexpected interrupt vector: ", frame->vector);
}
