/*
 * ABN OS - input subsystem.
 *
 * Drivers translate raw hardware data into abn_input_event_t and push it
 * here. Consumers (the v0 boot shell today, the future GUI and user-space
 * applications) only ever see abstract events, never hardware ports.
 */
#ifndef KERNEL_INPUT_H
#define KERNEL_INPUT_H

#include <abn/status.h>
#include <abn/types.h>

typedef enum {
    ABN_KEY_UNKNOWN = 0,
    ABN_KEY_A, ABN_KEY_B, ABN_KEY_C, ABN_KEY_D, ABN_KEY_E, ABN_KEY_F,
    ABN_KEY_G, ABN_KEY_H, ABN_KEY_I, ABN_KEY_J, ABN_KEY_K, ABN_KEY_L,
    ABN_KEY_M, ABN_KEY_N, ABN_KEY_O, ABN_KEY_P, ABN_KEY_Q, ABN_KEY_R,
    ABN_KEY_S, ABN_KEY_T, ABN_KEY_U, ABN_KEY_V, ABN_KEY_W, ABN_KEY_X,
    ABN_KEY_Y, ABN_KEY_Z,
    ABN_KEY_0, ABN_KEY_1, ABN_KEY_2, ABN_KEY_3, ABN_KEY_4,
    ABN_KEY_5, ABN_KEY_6, ABN_KEY_7, ABN_KEY_8, ABN_KEY_9,
    ABN_KEY_SPACE, ABN_KEY_ENTER, ABN_KEY_ESCAPE, ABN_KEY_BACKSPACE,
    ABN_KEY_TAB, ABN_KEY_MINUS, ABN_KEY_EQUALS, ABN_KEY_LEFT_BRACKET,
    ABN_KEY_RIGHT_BRACKET, ABN_KEY_BACKSLASH, ABN_KEY_SEMICOLON,
    ABN_KEY_APOSTROPHE, ABN_KEY_GRAVE, ABN_KEY_COMMA, ABN_KEY_PERIOD,
    ABN_KEY_SLASH, ABN_KEY_CAPS_LOCK,
    ABN_KEY_F1, ABN_KEY_F2, ABN_KEY_F3, ABN_KEY_F4, ABN_KEY_F5, ABN_KEY_F6,
    ABN_KEY_F7, ABN_KEY_F8, ABN_KEY_F9, ABN_KEY_F10, ABN_KEY_F11, ABN_KEY_F12,
    ABN_KEY_LEFT_SHIFT, ABN_KEY_RIGHT_SHIFT, ABN_KEY_LEFT_CTRL, ABN_KEY_LEFT_ALT,
    ABN_KEY_UP, ABN_KEY_DOWN, ABN_KEY_LEFT, ABN_KEY_RIGHT,
    ABN_KEY_COUNT
} abn_key_t;

typedef enum {
    ABN_INPUT_KEY_DOWN = 0,
    ABN_INPUT_KEY_UP,
} abn_input_event_type_t;

#define ABN_MOD_SHIFT 0x01u
#define ABN_MOD_CTRL  0x02u
#define ABN_MOD_ALT   0x04u
#define ABN_MOD_CAPS  0x08u

typedef struct {
    abn_input_event_type_t type;
    abn_key_t key;
    uint32_t modifiers;
    /* Printable ASCII for this event, or 0 when the key has no character. */
    char character;
} abn_input_event_t;

abn_status_t abn_input_initialize(void);
bool abn_input_is_ready(void);

/* Called by drivers from interrupt context. */
void abn_input_push_event(const abn_input_event_t *event);

/* Non-blocking; returns ABN_NOT_FOUND when the queue is empty. */
abn_status_t abn_input_poll_event(abn_input_event_t *out_event);

uint64_t abn_input_event_count(void);
uint64_t abn_input_dropped_count(void);

#endif /* KERNEL_INPUT_H */
