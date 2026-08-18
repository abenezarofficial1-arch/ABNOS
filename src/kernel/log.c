/*
 * ABN OS - kernel logging.
 *
 * Sinks are stored in a fixed array so that logging works before any memory
 * allocator exists.
 */
#include <abn/config.h>
#include <kernel/log.h>
#include <kernel/string.h>

#define ABN_LOG_MAX_SINKS 4

static abn_log_sink_fn g_sinks[ABN_LOG_MAX_SINKS];
static size_t g_sink_count;
static abn_log_level_t g_min_level = ABN_DEBUG ? ABN_LOG_DEBUG : ABN_LOG_INFO;

void abn_log_register_sink(abn_log_sink_fn sink)
{
    if (sink == NULL || g_sink_count >= ABN_LOG_MAX_SINKS) {
        return;
    }
    g_sinks[g_sink_count++] = sink;
}

void abn_log_set_min_level(abn_log_level_t level)
{
    g_min_level = level;
}

void abn_log_raw_n(const char *text, size_t length)
{
    if (text == NULL) {
        return;
    }
    for (size_t i = 0; i < g_sink_count; i++) {
        g_sinks[i](text, length);
    }
}

void abn_log_raw(const char *text)
{
    abn_log_raw_n(text, abn_strlen(text));
}

static const char *level_prefix(abn_log_level_t level)
{
    switch (level) {
    case ABN_LOG_DEBUG: return "[DEBUG] ";
    case ABN_LOG_INFO:  return "[INFO ] ";
    case ABN_LOG_WARN:  return "[WARN ] ";
    case ABN_LOG_ERROR: return "[ERROR] ";
    case ABN_LOG_PANIC: return "[PANIC] ";
    default:            return "[?????] ";
    }
}

void abn_log(abn_log_level_t level, const char *message)
{
    if (level < g_min_level) {
        return;
    }
    abn_log_raw(level_prefix(level));
    abn_log_raw(message);
    abn_log_raw("\n");
}

void abn_log_debug(const char *message) { abn_log(ABN_LOG_DEBUG, message); }
void abn_log_info(const char *message)  { abn_log(ABN_LOG_INFO, message); }
void abn_log_warn(const char *message)  { abn_log(ABN_LOG_WARN, message); }
void abn_log_error(const char *message) { abn_log(ABN_LOG_ERROR, message); }

static void log_with_value(abn_log_level_t level, const char *message,
                           uint64_t value, bool hexadecimal)
{
    char buffer[32];

    if (level < g_min_level) {
        return;
    }
    abn_log_raw(level_prefix(level));
    abn_log_raw(message);
    if (hexadecimal) {
        abn_log_raw("0x");
        abn_utoa_hex(value, buffer, sizeof(buffer), 1);
    } else {
        abn_utoa_dec(value, buffer, sizeof(buffer));
    }
    abn_log_raw(buffer);
    abn_log_raw("\n");
}

void abn_log_info_dec(const char *message, uint64_t value)
{
    log_with_value(ABN_LOG_INFO, message, value, false);
}

void abn_log_info_hex(const char *message, uint64_t value)
{
    log_with_value(ABN_LOG_INFO, message, value, true);
}

void abn_log_error_dec(const char *message, uint64_t value)
{
    log_with_value(ABN_LOG_ERROR, message, value, false);
}
