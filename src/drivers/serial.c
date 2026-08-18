/*
 * ABN OS - 16550 UART driver for the COM1 debug port.
 *
 * Register offsets and the loopback self-test follow the standard 16550
 * programming model used by PC-compatible hardware, QEMU and VirtualBox.
 */
#include <arch/x86_64/io.h>
#include <kernel/serial.h>
#include <kernel/string.h>

#define COM1_PORT 0x3F8

/* Register offsets from the port base. */
#define UART_DATA               0 /* DLAB=0: transmit/receive buffer */
#define UART_INTERRUPT_ENABLE   1 /* DLAB=0 */
#define UART_DIVISOR_LOW        0 /* DLAB=1 */
#define UART_DIVISOR_HIGH       1 /* DLAB=1 */
#define UART_FIFO_CONTROL       2
#define UART_LINE_CONTROL       3
#define UART_MODEM_CONTROL      4
#define UART_LINE_STATUS        5

#define UART_LCR_DLAB           0x80
#define UART_LCR_8N1            0x03 /* 8 data bits, no parity, 1 stop bit */
#define UART_FCR_ENABLE_CLEAR   0xC7 /* enable FIFO, clear both, 14-byte threshold */
#define UART_MCR_DTR_RTS_OUT2   0x0B
#define UART_MCR_LOOPBACK_TEST  0x1E
#define UART_MCR_NORMAL         0x0F
#define UART_LSR_TRANSMIT_EMPTY 0x20

/* 115200 baud = 115200 / divisor; divisor 1 keeps the fastest rate. */
#define UART_DIVISOR_115200 1

static bool g_ready;

abn_status_t abn_serial_initialize(void)
{
    g_ready = false;

    abn_outb(COM1_PORT + UART_INTERRUPT_ENABLE, 0x00); /* polled operation */
    abn_outb(COM1_PORT + UART_LINE_CONTROL, UART_LCR_DLAB);
    abn_outb(COM1_PORT + UART_DIVISOR_LOW, UART_DIVISOR_115200 & 0xFF);
    abn_outb(COM1_PORT + UART_DIVISOR_HIGH, (UART_DIVISOR_115200 >> 8) & 0xFF);
    abn_outb(COM1_PORT + UART_LINE_CONTROL, UART_LCR_8N1);
    abn_outb(COM1_PORT + UART_FIFO_CONTROL, UART_FCR_ENABLE_CLEAR);
    abn_outb(COM1_PORT + UART_MODEM_CONTROL, UART_MCR_DTR_RTS_OUT2);

    /* Loopback self-test: a byte written must come back unchanged. */
    abn_outb(COM1_PORT + UART_MODEM_CONTROL, UART_MCR_LOOPBACK_TEST);
    abn_outb(COM1_PORT + UART_DATA, 0xAE);
    if (abn_inb(COM1_PORT + UART_DATA) != 0xAE) {
        abn_outb(COM1_PORT + UART_MODEM_CONTROL, UART_MCR_NORMAL);
        return ABN_ERROR;
    }

    abn_outb(COM1_PORT + UART_MODEM_CONTROL, UART_MCR_NORMAL);
    g_ready = true;
    return ABN_OK;
}

bool abn_serial_is_ready(void)
{
    return g_ready;
}

static void wait_for_transmit_buffer(void)
{
    while ((abn_inb(COM1_PORT + UART_LINE_STATUS) & UART_LSR_TRANSMIT_EMPTY) == 0) {
        /* spin: the UART is drained by the host within microseconds */
    }
}

void abn_serial_putchar(char c)
{
    if (!g_ready) {
        return;
    }
    if (c == '\n') {
        wait_for_transmit_buffer();
        abn_outb(COM1_PORT + UART_DATA, '\r');
    }
    wait_for_transmit_buffer();
    abn_outb(COM1_PORT + UART_DATA, (uint8_t)c);
}

void abn_serial_write(const char *text, size_t length)
{
    if (text == NULL) {
        return;
    }
    for (size_t i = 0; i < length; i++) {
        abn_serial_putchar(text[i]);
    }
}

void abn_serial_write_string(const char *text)
{
    abn_serial_write(text, abn_strlen(text));
}

void abn_serial_write_dec(uint64_t value)
{
    char buffer[24];
    abn_utoa_dec(value, buffer, sizeof(buffer));
    abn_serial_write_string(buffer);
}

void abn_serial_write_hex(uint64_t value)
{
    char buffer[24];
    abn_serial_write_string("0x");
    abn_utoa_hex(value, buffer, sizeof(buffer), 1);
    abn_serial_write_string(buffer);
}
