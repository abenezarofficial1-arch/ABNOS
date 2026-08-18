/*
 * ABN OS - kernel core and boot sequence.
 *
 * Layer 2 of the architecture (see ARCHITECTURE.md): this file owns the
 * order in which subsystems come up and reports the honest result of each
 * one. It contains no hardware knowledge of its own.
 */
#include <abn/config.h>
#include <abn/status.h>
#include <abn/version.h>
#include <arch/x86_64/cpu.h>
#include <arch/x86_64/gdt.h>
#include <kernel/console.h>
#include <kernel/framebuffer.h>
#include <kernel/input.h>
#include <kernel/interrupts.h>
#include <kernel/kernel.h>
#include <kernel/keyboard.h>
#include <kernel/log.h>
#include <kernel/memory.h>
#include <kernel/panic.h>
#include <kernel/serial.h>
#include <kernel/string.h>
#include <kernel/timer.h>
#include <limine.h>

/* ------------------------------------------------------------------ */
/* Bootloader interface                                               */
/* ------------------------------------------------------------------ */

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_bootloader_info_request bootloader_info_request = {
    .id = LIMINE_BOOTLOADER_INFO_REQUEST,
    .revision = 0,
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0,
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0,
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST,
    .revision = 0,
};

#define ABN_KERNEL_STACK_SIZE (64 * 1024)

__attribute__((used, section(".limine_requests")))
static volatile struct limine_stack_size_request stack_size_request = {
    .id = LIMINE_STACK_SIZE_REQUEST,
    .revision = 0,
    .stack_size = ABN_KERNEL_STACK_SIZE,
};

__attribute__((used, section(".limine_requests_start")))
static volatile LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile LIMINE_REQUESTS_END_MARKER;

/* ------------------------------------------------------------------ */
/* Boot status tracking                                               */
/* ------------------------------------------------------------------ */

typedef enum {
    STEP_BOOTLOADER = 0,
    STEP_CPU,
    STEP_STACK,
    STEP_SERIAL,
    STEP_FRAMEBUFFER,
    STEP_CONSOLE,
    STEP_GDT,
    STEP_IDT,
    STEP_MEMORY_MAP,
    STEP_PMM,
    STEP_INPUT,
    STEP_TIMER,
    STEP_KEYBOARD,
    STEP_COUNT
} boot_step_t;

static const char *const g_step_names[STEP_COUNT] = {
    "Bootloader information",
    "CPU environment",
    "Kernel stack",
    "Serial logging",
    "Framebuffer",
    "Console",
    "GDT",
    "IDT and exception handlers",
    "Memory map",
    "Physical memory manager",
    "Input subsystem",
    "Timer",
    "Keyboard",
};

static abn_status_t g_step_status[STEP_COUNT];

static void record(boot_step_t step, abn_status_t status)
{
    g_step_status[step] = status;

    /* Mirror progress to serial immediately: if a later step hangs the
     * machine, the log still shows how far the boot got. */
    abn_log_raw(status == ABN_OK ? "[ OK ] " : "[FAIL] ");
    abn_log_raw(g_step_names[step]);
    if (status != ABN_OK) {
        abn_log_raw(" (");
        abn_log_raw(abn_status_string(status));
        abn_log_raw(")");
    }
    abn_log_raw("\n");
}

/* ------------------------------------------------------------------ */
/* Boot screen                                                        */
/* ------------------------------------------------------------------ */

#define BOOT_RULE \
    "==============================================================\n"
#define BOOT_THIN_RULE \
    "--------------------------------------------------------------\n"

static void write_value_line(const char *label, const char *value)
{
    abn_log_raw(label);
    abn_log_raw(value);
    abn_log_raw("\n");
}

static void write_dec_line(const char *label, uint64_t value, const char *suffix)
{
    char buffer[24];

    abn_log_raw(label);
    abn_utoa_dec(value, buffer, sizeof(buffer));
    abn_log_raw(buffer);
    abn_log_raw(suffix);
    abn_log_raw("\n");
}

static void print_boot_screen(void)
{
    abn_log_raw("\n");
    abn_log_raw(BOOT_RULE);
    abn_log_raw("                         ABN OS\n");
    abn_log_raw("                  v0 - NEWBORN FOUNDATION\n");
    abn_log_raw(BOOT_RULE);
    abn_log_raw("\n");

    for (int step = 0; step < STEP_COUNT; step++) {
        abn_log_raw(g_step_status[step] == ABN_OK ? "[ OK ] " : "[FAIL] ");
        abn_log_raw(g_step_names[step]);
        if (g_step_status[step] != ABN_OK) {
            abn_log_raw(" (");
            abn_log_raw(abn_status_string(g_step_status[step]));
            abn_log_raw(")");
        }
        abn_log_raw("\n");
    }

    abn_log_raw("\n");
    abn_log_raw(BOOT_THIN_RULE);
    abn_log_raw("\n");

    char cpu_vendor[13];
    abn_cpu_vendor_string(cpu_vendor);

    write_value_line("Version            ", ABN_VERSION_STRING " (" ABN_GENERATION
                                            " " ABN_CODENAME ")");
    write_value_line("Build              ", ABN_BUILD_TYPE_STRING);
    write_value_line("Architecture       ", ABN_ARCH_STRING);
    write_value_line("CPU vendor         ", cpu_vendor);

    if (bootloader_info_request.response != NULL) {
        abn_log_raw("Bootloader         ");
        abn_log_raw(bootloader_info_request.response->name);
        abn_log_raw(" ");
        abn_log_raw(bootloader_info_request.response->version);
        abn_log_raw("\n");
    }

    if (abn_framebuffer_is_ready()) {
        const abn_framebuffer_info_t *info = abn_framebuffer_info();
        char buffer[24];

        abn_log_raw("Framebuffer        ");
        abn_utoa_dec(info->width, buffer, sizeof(buffer));
        abn_log_raw(buffer);
        abn_log_raw("x");
        abn_utoa_dec(info->height, buffer, sizeof(buffer));
        abn_log_raw(buffer);
        abn_log_raw("x");
        abn_utoa_dec(info->bits_per_pixel, buffer, sizeof(buffer));
        abn_log_raw(buffer);
        abn_log_raw("\n");
    }

    if (abn_pmm_is_ready()) {
        const abn_memory_stats_t *stats = abn_memory_stats();
        write_dec_line("Memory total       ", stats->total_bytes / (1024 * 1024), " MiB");
        write_dec_line("Memory usable      ", stats->usable_bytes / (1024 * 1024), " MiB");
        write_dec_line("Free frames        ", stats->free_frames, " x 4 KiB");
    }

    if (abn_timer_is_ready()) {
        write_dec_line("Timer              ", abn_timer_frequency(), " Hz");
    }

    abn_log_raw("\n");
    abn_log_raw(BOOT_THIN_RULE);
    abn_log_raw("ABN OS kernel started. Kernel status: ONLINE\n");
    abn_log_raw(BOOT_THIN_RULE);
}

/* ------------------------------------------------------------------ */
/* Boot sequence                                                      */
/* ------------------------------------------------------------------ */

static abn_status_t init_bootloader_info(void)
{
    if (!LIMINE_BASE_REVISION_SUPPORTED) {
        return ABN_UNSUPPORTED;
    }
    if (memmap_request.response == NULL || memmap_request.response->entry_count == 0) {
        return ABN_ERROR;
    }
    if (hhdm_request.response == NULL) {
        return ABN_ERROR;
    }
    return ABN_OK;
}

static abn_status_t init_cpu_environment(void)
{
    /* Long mode is a precondition of the Limine protocol; verify the state
     * the bootloader promised instead of assuming it. */
    if ((abn_cpu_read_cr0() & 0x1) == 0) {          /* CR0.PE */
        return ABN_UNSUPPORTED;
    }
    if ((abn_cpu_read_cr0() & (1ULL << 31)) == 0) { /* CR0.PG */
        return ABN_UNSUPPORTED;
    }
    if ((abn_cpu_read_cr4() & (1ULL << 5)) == 0) {  /* CR4.PAE */
        return ABN_UNSUPPORTED;
    }
    if (abn_cpu_interrupts_enabled()) {
        /* The protocol guarantees IF is clear at entry. */
        return ABN_ERROR;
    }
    return ABN_OK;
}

static abn_status_t init_kernel_stack(void)
{
    uint64_t rsp;
    __asm__ volatile("mov %%rsp, %0" : "=r"(rsp));

    if (rsp == 0) {
        return ABN_ERROR;
    }
    /* The bootloader only guarantees the requested stack size if it
     * acknowledged the request. */
    if (stack_size_request.response == NULL) {
        return ABN_NOT_READY;
    }
    return ABN_OK;
}

static abn_status_t init_framebuffer(void)
{
    if (framebuffer_request.response == NULL ||
        framebuffer_request.response->framebuffer_count == 0) {
        return ABN_NOT_FOUND;
    }
    return abn_framebuffer_initialize(framebuffer_request.response->framebuffers[0]);
}

static abn_status_t init_memory_map(void)
{
    if (hhdm_request.response == NULL || memmap_request.response == NULL) {
        return ABN_NOT_READY;
    }
    abn_memory_set_hhdm_offset(hhdm_request.response->offset);
    return ABN_OK;
}

static void console_log_sink(const char *text, size_t length)
{
    abn_console_write(text, length);
}

static void serial_log_sink(const char *text, size_t length)
{
    abn_serial_write(text, length);
}

/* ------------------------------------------------------------------ */
/* Interactive loop                                                   */
/* ------------------------------------------------------------------ */

/* F1: proof that the timer and the physical allocator keep working after
 * boot, without needing a shell. */
static void print_runtime_status(void)
{
    const abn_memory_stats_t *stats = abn_memory_stats();

    abn_log_raw("\n");
    write_dec_line("Uptime             ", abn_timer_uptime_ms(), " ms");
    write_dec_line("Timer ticks        ", abn_timer_ticks(), "");
    write_dec_line("Free frames        ", stats->free_frames, "");
    write_dec_line("Key events         ", abn_input_event_count(), "");
    write_dec_line("Dropped events     ", abn_input_dropped_count(), "");
}

static void kernel_loop(void)
{
    abn_input_event_t event;

    abn_log_raw("\nType to test the keyboard. F1 = status, ESC = halt.\n");
    abn_log_raw("abn> ");

    for (;;) {
        while (abn_input_poll_event(&event) == ABN_OK) {
            if (event.type != ABN_INPUT_KEY_DOWN) {
                continue;
            }
            if (event.key == ABN_KEY_F1) {
                print_runtime_status();
                abn_log_raw("abn> ");
                continue;
            }
            if (event.key == ABN_KEY_ESCAPE) {
                abn_log_raw("\nESC pressed: halting ABN OS.\n");
                abn_halt_forever();
            }
            if (event.character != '\0') {
                char c = event.character;
                abn_log_raw_n(&c, 1);
                if (c == '\n') {
                    abn_log_raw("abn> ");
                }
            }
        }

        /* Nothing to do until the next interrupt. */
        abn_cpu_hlt();
    }
}

void abn_halt_forever(void)
{
    abn_cpu_cli();
    for (;;) {
        abn_cpu_hlt();
    }
}

/* Entry point: called by the bootloader (see linker.ld). */
void abn_kernel_entry(void);

void abn_kernel_entry(void)
{
    abn_kernel_main();
    abn_panic("abn_kernel_main returned");
}

void abn_kernel_main(void)
{
    /* Serial first: it is the only output that works if everything else
     * fails, and it is what the QEMU/VirtualBox boot logs capture. */
    abn_status_t serial_status = abn_serial_initialize();
    if (serial_status == ABN_OK) {
        abn_log_register_sink(serial_log_sink);
    }

    abn_log_raw("\n" ABN_OS_NAME " " ABN_VERSION_STRING " (" ABN_GENERATION " "
                ABN_CODENAME ") kernel starting\n");

    record(STEP_BOOTLOADER, init_bootloader_info());
    if (g_step_status[STEP_BOOTLOADER] != ABN_OK) {
        abn_panic("Bootloader did not satisfy the required Limine requests");
    }

    record(STEP_CPU, init_cpu_environment());
    if (g_step_status[STEP_CPU] != ABN_OK) {
        abn_panic("Unsupported CPU environment");
    }

    record(STEP_STACK, init_kernel_stack());
    record(STEP_SERIAL, serial_status);

    record(STEP_FRAMEBUFFER, init_framebuffer());

    abn_status_t console_status = ABN_NOT_READY;
    if (g_step_status[STEP_FRAMEBUFFER] == ABN_OK) {
        console_status = abn_console_initialize();
        if (console_status == ABN_OK) {
            abn_log_register_sink(console_log_sink);
        }
    }
    record(STEP_CONSOLE, console_status);

    record(STEP_GDT, abn_gdt_initialize());
    if (g_step_status[STEP_GDT] != ABN_OK) {
        abn_panic("GDT initialization failed");
    }

    record(STEP_IDT, abn_interrupts_initialize());
    if (g_step_status[STEP_IDT] != ABN_OK) {
        abn_panic("Interrupt initialization failed");
    }

    record(STEP_MEMORY_MAP, init_memory_map());
    if (g_step_status[STEP_MEMORY_MAP] != ABN_OK) {
        abn_panic("Memory map unavailable");
    }

    record(STEP_PMM, abn_memory_initialize(memmap_request.response));
    if (g_step_status[STEP_PMM] != ABN_OK) {
        abn_panic("Physical memory manager initialization failed");
    }

    record(STEP_INPUT, abn_input_initialize());
    record(STEP_TIMER, abn_timer_initialize(ABN_TIMER_HZ));
    record(STEP_KEYBOARD, abn_keyboard_initialize());

    abn_interrupts_enable();

    print_boot_screen();
    kernel_loop();
}
