#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/logging/log.h>
#include "rpmesg.h"

LOG_MODULE_REGISTER(uart_char_test, LOG_LEVEL_INF);

#define printk(...) printk_override(__VA_ARGS__)

/* UART device */
static const struct device *uart_dev;

/* TX state */
static char tx_char;
static int tx_repeat;
static volatile bool tx_busy;

/* Cycle control */
#define TOTAL_CYCLES 5
static int cycle_count;

/* ---------------- UART ISR ---------------- */
static void uart_isr(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);

    if (!uart_irq_update(dev)) {
        return;
    }

    if (uart_irq_tx_ready(dev)) {

        if (tx_repeat > 0) {
            uart_fifo_fill(dev, (uint8_t *)&tx_char, 1);
            tx_repeat--;
        } else {
            uart_irq_tx_disable(dev);
            tx_busy = false;
            printk("TX done (cycle %d)\n", cycle_count);
        }
    }
}

/* ---------------- MAIN ---------------- */
int main(void)
{
    rpmsg_system_init();
    rpmsg_start_threads();
    send_message_to_linux("UART finite char TX test started");

    uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart1));
    if (!device_is_ready(uart_dev)) {
        printk("UART not ready\n");
        return 0;
    }

    uart_irq_callback_set(uart_dev, uart_isr);

    while (cycle_count < TOTAL_CYCLES) {

        /* ---- Send 'A' once ---- */
        tx_busy = true;
        tx_char = 'A';
        tx_repeat = 1;

/*        uart_fifo_fill(uart_dev, (uint8_t *)&tx_char, 1);
        tx_repeat--;

        uart_irq_tx_enable(uart_dev);
        printk("TX started: 'A'\n");

        while (tx_busy) {
            k_sleep(K_MSEC(1));
        }

        k_sleep(K_MSEC(200));
*/
int sent;

sent = uart_fifo_fill(uart_dev, (uint8_t *)&tx_char, 1);

printk("fifo_fill returned %d\n", sent);

if (sent == 1) {
    tx_repeat--;
    uart_irq_tx_enable(uart_dev);
} else {
    printk("FIFO NOT READY, A NOT QUEUED\n");
}

        /* ---- Send 'B' five times ---- */
        tx_busy = true;
        tx_char = 'B';
        tx_repeat = 5;

        uart_fifo_fill(uart_dev, (uint8_t *)&tx_char, 1);
        tx_repeat--;

        uart_irq_tx_enable(uart_dev);
        printk("TX started: 'B' x5\n");

        while (tx_busy) {
            k_sleep(K_MSEC(1));
        }

        cycle_count++;
        k_sleep(K_MSEC(500));
    }

    printk("UART finite TX test completed\n");

    /* Stop all UART activity */
    while (1) {
        k_sleep(K_FOREVER);
    }
}

