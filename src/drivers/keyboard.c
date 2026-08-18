/*
 * ABN OS - PS/2 keyboard driver (scan code set 1).
 *
 * The 8042 controller delivers one byte per event on IRQ 1. Bit 7 of the
 * byte distinguishes press (0) from release (1); 0xE0 introduces a two-byte
 * extended sequence (arrow keys and friends).
 */
#include <arch/x86_64/io.h>
#include <kernel/input.h>
#include <kernel/interrupts.h>
#include <kernel/keyboard.h>
#include <kernel/log.h>

#define PS2_DATA_PORT   0x60
#define PS2_STATUS_PORT 0x64

#define PS2_STATUS_OUTPUT_FULL 0x01

#define KEYBOARD_IRQ_LINE 1

#define SCANCODE_RELEASE_FLAG 0x80
#define SCANCODE_EXTENDED     0xE0

#define SCANCODE_TABLE_SIZE 0x60

static bool g_ready;
static bool g_extended_pending;
static uint32_t g_modifiers;

/* Scan code set 1, base (non-extended) codes 0x00..0x5F. */
static const abn_key_t g_scancode_to_key[SCANCODE_TABLE_SIZE] = {
    [0x01] = ABN_KEY_ESCAPE,
    [0x02] = ABN_KEY_1, [0x03] = ABN_KEY_2, [0x04] = ABN_KEY_3, [0x05] = ABN_KEY_4,
    [0x06] = ABN_KEY_5, [0x07] = ABN_KEY_6, [0x08] = ABN_KEY_7, [0x09] = ABN_KEY_8,
    [0x0A] = ABN_KEY_9, [0x0B] = ABN_KEY_0,
    [0x0C] = ABN_KEY_MINUS, [0x0D] = ABN_KEY_EQUALS,
    [0x0E] = ABN_KEY_BACKSPACE, [0x0F] = ABN_KEY_TAB,
    [0x10] = ABN_KEY_Q, [0x11] = ABN_KEY_W, [0x12] = ABN_KEY_E, [0x13] = ABN_KEY_R,
    [0x14] = ABN_KEY_T, [0x15] = ABN_KEY_Y, [0x16] = ABN_KEY_U, [0x17] = ABN_KEY_I,
    [0x18] = ABN_KEY_O, [0x19] = ABN_KEY_P,
    [0x1A] = ABN_KEY_LEFT_BRACKET, [0x1B] = ABN_KEY_RIGHT_BRACKET,
    [0x1C] = ABN_KEY_ENTER, [0x1D] = ABN_KEY_LEFT_CTRL,
    [0x1E] = ABN_KEY_A, [0x1F] = ABN_KEY_S, [0x20] = ABN_KEY_D, [0x21] = ABN_KEY_F,
    [0x22] = ABN_KEY_G, [0x23] = ABN_KEY_H, [0x24] = ABN_KEY_J, [0x25] = ABN_KEY_K,
    [0x26] = ABN_KEY_L,
    [0x27] = ABN_KEY_SEMICOLON, [0x28] = ABN_KEY_APOSTROPHE, [0x29] = ABN_KEY_GRAVE,
    [0x2A] = ABN_KEY_LEFT_SHIFT, [0x2B] = ABN_KEY_BACKSLASH,
    [0x2C] = ABN_KEY_Z, [0x2D] = ABN_KEY_X, [0x2E] = ABN_KEY_C, [0x2F] = ABN_KEY_V,
    [0x30] = ABN_KEY_B, [0x31] = ABN_KEY_N, [0x32] = ABN_KEY_M,
    [0x33] = ABN_KEY_COMMA, [0x34] = ABN_KEY_PERIOD, [0x35] = ABN_KEY_SLASH,
    [0x36] = ABN_KEY_RIGHT_SHIFT,
    [0x38] = ABN_KEY_LEFT_ALT, [0x39] = ABN_KEY_SPACE, [0x3A] = ABN_KEY_CAPS_LOCK,
    [0x3B] = ABN_KEY_F1, [0x3C] = ABN_KEY_F2, [0x3D] = ABN_KEY_F3, [0x3E] = ABN_KEY_F4,
    [0x3F] = ABN_KEY_F5, [0x40] = ABN_KEY_F6, [0x41] = ABN_KEY_F7, [0x42] = ABN_KEY_F8,
    [0x43] = ABN_KEY_F9, [0x44] = ABN_KEY_F10,
    [0x57] = ABN_KEY_F11, [0x58] = ABN_KEY_F12,
};

/* Extended (0xE0 prefixed) codes that v0 cares about. */
static abn_key_t extended_key(uint8_t scancode)
{
    switch (scancode) {
    case 0x48: return ABN_KEY_UP;
    case 0x50: return ABN_KEY_DOWN;
    case 0x4B: return ABN_KEY_LEFT;
    case 0x4D: return ABN_KEY_RIGHT;
    default:   return ABN_KEY_UNKNOWN;
    }
}

static char key_to_character(abn_key_t key, uint32_t modifiers)
{
    bool shift = (modifiers & ABN_MOD_SHIFT) != 0;
    bool caps = (modifiers & ABN_MOD_CAPS) != 0;

    if (key >= ABN_KEY_A && key <= ABN_KEY_Z) {
        char base = (char)('a' + (key - ABN_KEY_A));
        bool upper = shift ^ caps;
        return upper ? (char)(base - 'a' + 'A') : base;
    }
    if (key >= ABN_KEY_0 && key <= ABN_KEY_9) {
        static const char shifted_digits[] = ")!@#$%^&*(";
        int digit = (int)(key - ABN_KEY_0);
        return shift ? shifted_digits[digit] : (char)('0' + digit);
    }

    switch (key) {
    case ABN_KEY_SPACE:         return ' ';
    case ABN_KEY_ENTER:         return '\n';
    case ABN_KEY_TAB:           return '\t';
    case ABN_KEY_BACKSPACE:     return '\b';
    case ABN_KEY_MINUS:         return shift ? '_' : '-';
    case ABN_KEY_EQUALS:        return shift ? '+' : '=';
    case ABN_KEY_LEFT_BRACKET:  return shift ? '{' : '[';
    case ABN_KEY_RIGHT_BRACKET: return shift ? '}' : ']';
    case ABN_KEY_BACKSLASH:     return shift ? '|' : '\\';
    case ABN_KEY_SEMICOLON:     return shift ? ':' : ';';
    case ABN_KEY_APOSTROPHE:    return shift ? '"' : '\'';
    case ABN_KEY_GRAVE:         return shift ? '~' : '`';
    case ABN_KEY_COMMA:         return shift ? '<' : ',';
    case ABN_KEY_PERIOD:        return shift ? '>' : '.';
    case ABN_KEY_SLASH:         return shift ? '?' : '/';
    default:                    return '\0';
    }
}

static void update_modifiers(abn_key_t key, bool pressed)
{
    uint32_t bit = 0;

    switch (key) {
    case ABN_KEY_LEFT_SHIFT:
    case ABN_KEY_RIGHT_SHIFT: bit = ABN_MOD_SHIFT; break;
    case ABN_KEY_LEFT_CTRL:   bit = ABN_MOD_CTRL; break;
    case ABN_KEY_LEFT_ALT:    bit = ABN_MOD_ALT; break;
    case ABN_KEY_CAPS_LOCK:
        if (pressed) {
            g_modifiers ^= ABN_MOD_CAPS; /* caps lock toggles on press only */
        }
        return;
    default:
        return;
    }

    if (pressed) {
        g_modifiers |= bit;
    } else {
        g_modifiers &= ~bit;
    }
}

static void keyboard_irq_handler(abn_interrupt_frame_t *frame)
{
    (void)frame;

    uint8_t byte = abn_inb(PS2_DATA_PORT);

    if (byte == SCANCODE_EXTENDED) {
        g_extended_pending = true;
        return;
    }

    bool released = (byte & SCANCODE_RELEASE_FLAG) != 0;
    uint8_t code = (uint8_t)(byte & ~SCANCODE_RELEASE_FLAG);
    abn_key_t key;

    if (g_extended_pending) {
        g_extended_pending = false;
        key = extended_key(code);
    } else {
        key = (code < SCANCODE_TABLE_SIZE) ? g_scancode_to_key[code] : ABN_KEY_UNKNOWN;
    }

    if (key == ABN_KEY_UNKNOWN) {
        return;
    }

    update_modifiers(key, !released);

    abn_input_event_t event = {
        .type = released ? ABN_INPUT_KEY_UP : ABN_INPUT_KEY_DOWN,
        .key = key,
        .modifiers = g_modifiers,
        .character = released ? '\0' : key_to_character(key, g_modifiers),
    };
    abn_input_push_event(&event);
}

abn_status_t abn_keyboard_initialize(void)
{
    if (!abn_input_is_ready()) {
        return ABN_NOT_READY;
    }

    g_modifiers = 0;
    g_extended_pending = false;

    /* Drain anything the firmware left in the controller's output buffer. */
    for (int i = 0; i < 16; i++) {
        if ((abn_inb(PS2_STATUS_PORT) & PS2_STATUS_OUTPUT_FULL) == 0) {
            break;
        }
        (void)abn_inb(PS2_DATA_PORT);
    }

    abn_status_t status = abn_irq_register(KEYBOARD_IRQ_LINE, keyboard_irq_handler);
    if (status != ABN_OK) {
        return status;
    }

    g_ready = true;
    return ABN_OK;
}

bool abn_keyboard_is_ready(void)
{
    return g_ready;
}
