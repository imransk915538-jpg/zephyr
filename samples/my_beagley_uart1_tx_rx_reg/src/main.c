#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/sys_io.h>

#include "rpmesg.h"

LOG_MODULE_REGISTER(app_main, LOG_LEVEL_INF);

#define printk(...) printk_override(__VA_ARGS__)
#define printf(...) printk_override(__VA_ARGS__)

/* UART1 base address from DTS */
#define UART1_BASE 0x02810000

/* Simple helper to read 32-bit register */
static inline uint32_t reg32(uint32_t offset)
{
    return sys_read32(UART1_BASE + offset);
}

/* Read the most important UART registers */
static void dump_uart1_key_regs(const char *tag)
{
    printk("----- UART1 REGISTERS (%s) -----\n", tag);

    printk("LCR   (0x0C): 0x%08x\n", reg32(0x0C));
    printk("LSR   (0x14): 0x%08x\n", reg32(0x14));
    printk("IIR   (0x08): 0x%08x\n", reg32(0x08));
    printk("RXFIFO_LVL (0x64): 0x%08x\n", reg32(0x64));
    printk("TXFIFO_LVL (0x68): 0x%08x\n", reg32(0x68));

    printk("--------------------------------\n");
}

static const struct device *uart1;

void uart1_init(void)
{
    uart1 = DEVICE_DT_GET(DT_NODELABEL(uart1));
    if (!device_is_ready(uart1)) {
        printk("UART1 not ready!\n");
    } else {
        printk("UART1 ready\n");
    }
}

int main(void)
{
    LOG_INF("Starting main app with RPMsg");

    rpmsg_system_init();
    rpmsg_start_threads();

    printk("Hello from Zephyr main app!\n");
    send_message_to_linux("RPMsg up and running");

    /* Initialize UART1 */
    uart1_init();

    uint8_t c;

    while (1) {

        /* 🔵 BEFORE polling — print register state */
//        dump_uart1_key_regs("BEFORE POLL");

        /* STEP 1 — POLL RX FROM UART1 (PuTTY input) */
        if (uart_poll_in(uart1, &c) == 0) {

            /* 🔵 AFTER RX but BEFORE TX */
            dump_uart1_key_regs("AFTER RX BEFORE TX");

            uart_poll_out(uart1, c + 1);  // echo received char shifted

            /* 🔵 AFTER TX */
            dump_uart1_key_regs("AFTER TX");
        }

        k_msleep(10);
    }

    return 0;
}

