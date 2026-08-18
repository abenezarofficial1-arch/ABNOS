/*
 * ABN OS - kernel panic.
 */
#include <arch/x86_64/cpu.h>
#include <kernel/console.h>
#include <kernel/kernel.h>
#include <kernel/log.h>
#include <kernel/panic.h>
#include <kernel/string.h>

#define ABN_PANIC_RULE \
    "=================================================================\n"

static void panic_report(const char *reason, const char *file, uint32_t line)
{
    char buffer[24];

    if (abn_console_is_ready()) {
        abn_console_set_color(0x00FF5555);
    }

    abn_log_raw("\n");
    abn_log_raw(ABN_PANIC_RULE);
    abn_log_raw("                     ABN OS KERNEL PANIC\n");
    abn_log_raw(ABN_PANIC_RULE);
    abn_log_raw("\nReason:\n");
    abn_log_raw(reason != NULL ? reason : "(unspecified)");
    abn_log_raw("\n");

    if (file != NULL) {
        abn_log_raw("\nLocation:\n");
        abn_log_raw(file);
        abn_log_raw(":");
        abn_utoa_dec(line, buffer, sizeof(buffer));
        abn_log_raw(buffer);
        abn_log_raw("\n");
    }

    abn_log_raw("\nKernel cannot safely continue.\n");
    abn_log_raw("System halted.\n");
    abn_log_raw(ABN_PANIC_RULE);
}

void abn_panic(const char *reason)
{
    abn_cpu_cli();
    panic_report(reason, NULL, 0);
    abn_halt_forever();
}

void abn_panic_at(const char *reason, const char *file, uint32_t line)
{
    abn_cpu_cli();
    panic_report(reason, file, line);
    abn_halt_forever();
}
