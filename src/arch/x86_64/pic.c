/*
 * ABN OS - 8259A PIC driver.
 *
 * Initialization words follow the 8259A datasheet: ICW1 (init + ICW4),
 * ICW2 (vector offset), ICW3 (cascade wiring), ICW4 (8086 mode).
 */
#include <arch/x86_64/io.h>
#include <arch/x86_64/pic.h>

#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1

#define PIC_EOI      0x20

#define ICW1_INIT    0x10
#define ICW1_ICW4    0x01
#define ICW4_8086    0x01

#define PIC_CASCADE_IRQ 2

void abn_pic_remap(void)
{
    uint8_t mask1 = abn_inb(PIC1_DATA);
    uint8_t mask2 = abn_inb(PIC2_DATA);

    abn_outb(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);
    abn_io_wait();
    abn_outb(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);
    abn_io_wait();

    abn_outb(PIC1_DATA, ABN_PIC_IRQ_BASE_VECTOR);      /* IRQ 0..7  -> 32..39 */
    abn_io_wait();
    abn_outb(PIC2_DATA, ABN_PIC_IRQ_BASE_VECTOR + 8);  /* IRQ 8..15 -> 40..47 */
    abn_io_wait();

    abn_outb(PIC1_DATA, 1 << PIC_CASCADE_IRQ); /* slave is wired to IRQ 2 */
    abn_io_wait();
    abn_outb(PIC2_DATA, PIC_CASCADE_IRQ);      /* slave identity */
    abn_io_wait();

    abn_outb(PIC1_DATA, ICW4_8086);
    abn_io_wait();
    abn_outb(PIC2_DATA, ICW4_8086);
    abn_io_wait();

    abn_outb(PIC1_DATA, mask1);
    abn_outb(PIC2_DATA, mask2);
}

void abn_pic_send_eoi(uint8_t irq_line)
{
    if (irq_line >= 8) {
        abn_outb(PIC2_COMMAND, PIC_EOI);
    }
    abn_outb(PIC1_COMMAND, PIC_EOI);
}

void abn_pic_mask_irq(uint8_t irq_line)
{
    uint16_t port = (irq_line < 8) ? PIC1_DATA : PIC2_DATA;
    uint8_t bit = (uint8_t)(irq_line < 8 ? irq_line : irq_line - 8);
    abn_outb(port, (uint8_t)(abn_inb(port) | (1u << bit)));
}

void abn_pic_unmask_irq(uint8_t irq_line)
{
    uint16_t port = (irq_line < 8) ? PIC1_DATA : PIC2_DATA;
    uint8_t bit = (uint8_t)(irq_line < 8 ? irq_line : irq_line - 8);
    abn_outb(port, (uint8_t)(abn_inb(port) & ~(1u << bit)));

    /* Traffic from the slave PIC only reaches the CPU if the cascade line
     * on the master is open as well. */
    if (irq_line >= 8) {
        abn_outb(PIC1_DATA, (uint8_t)(abn_inb(PIC1_DATA) & ~(1u << PIC_CASCADE_IRQ)));
    }
}

void abn_pic_mask_all(void)
{
    abn_outb(PIC1_DATA, 0xFF);
    abn_outb(PIC2_DATA, 0xFF);
}
