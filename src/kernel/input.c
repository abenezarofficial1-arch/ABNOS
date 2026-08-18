/*
 * ABN OS - input subsystem.
 *
 * A single-producer (IRQ context) / single-consumer (kernel loop) ring
 * buffer. Events are dropped rather than overwriting older ones when the
 * queue is full, and the drop count is exposed for diagnostics.
 */
#include <kernel/input.h>
#include <kernel/string.h>

#define ABN_INPUT_QUEUE_SIZE 64

static abn_input_event_t g_queue[ABN_INPUT_QUEUE_SIZE];
static volatile uint32_t g_head; /* written by the producer */
static volatile uint32_t g_tail; /* written by the consumer */
static volatile uint64_t g_event_count;
static volatile uint64_t g_dropped_count;
static bool g_ready;

abn_status_t abn_input_initialize(void)
{
    abn_memset(g_queue, 0, sizeof(g_queue));
    g_head = 0;
    g_tail = 0;
    g_event_count = 0;
    g_dropped_count = 0;
    g_ready = true;
    return ABN_OK;
}

bool abn_input_is_ready(void)
{
    return g_ready;
}

void abn_input_push_event(const abn_input_event_t *event)
{
    if (!g_ready || event == NULL) {
        return;
    }

    uint32_t next_head = (g_head + 1) % ABN_INPUT_QUEUE_SIZE;
    if (next_head == g_tail) {
        g_dropped_count++;
        return;
    }

    g_queue[g_head] = *event;
    g_head = next_head;
    g_event_count++;
}

abn_status_t abn_input_poll_event(abn_input_event_t *out_event)
{
    if (!g_ready) {
        return ABN_NOT_READY;
    }
    if (out_event == NULL) {
        return ABN_INVALID_ARGUMENT;
    }
    if (g_tail == g_head) {
        return ABN_NOT_FOUND;
    }

    *out_event = g_queue[g_tail];
    g_tail = (g_tail + 1) % ABN_INPUT_QUEUE_SIZE;
    return ABN_OK;
}

uint64_t abn_input_event_count(void) { return g_event_count; }
uint64_t abn_input_dropped_count(void) { return g_dropped_count; }
