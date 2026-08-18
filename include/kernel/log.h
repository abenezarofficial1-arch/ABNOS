/*
 * ABN OS - kernel logging.
 *
 * The log interface is deliberately independent of the output device: sinks
 * (serial, framebuffer console) register themselves and the log layer fans
 * every message out to whichever sinks are currently enabled. There is no
 * printf; formatting is done with explicit, bounded helpers.
 */
#ifndef KERNEL_LOG_H
#define KERNEL_LOG_H

#include <abn/types.h>

typedef enum {
    ABN_LOG_DEBUG = 0,
    ABN_LOG_INFO,
    ABN_LOG_WARN,
    ABN_LOG_ERROR,
    ABN_LOG_PANIC,
} abn_log_level_t;

typedef void (*abn_log_sink_fn)(const char *text, size_t length);

/* A sink is any device that can accept a run of characters. */
void abn_log_register_sink(abn_log_sink_fn sink);
void abn_log_set_min_level(abn_log_level_t level);

/* Raw output: no level prefix, no newline appended. */
void abn_log_raw(const char *text);
void abn_log_raw_n(const char *text, size_t length);

void abn_log(abn_log_level_t level, const char *message);
void abn_log_debug(const char *message);
void abn_log_info(const char *message);
void abn_log_warn(const char *message);
void abn_log_error(const char *message);

/* Message followed by a value, e.g. "entries: 42". */
void abn_log_info_dec(const char *message, uint64_t value);
void abn_log_info_hex(const char *message, uint64_t value);
void abn_log_error_dec(const char *message, uint64_t value);

#endif /* KERNEL_LOG_H */
