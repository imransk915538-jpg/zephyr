#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include "rpmesg.h"

#define printk(...) printk_override(__VA_ARGS__)

static const struct device *uart_dev;

static char tx_char;
static int tx_repeat;
static volatile bool tx_busy;

/* UART ISR */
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
            /* REAL TX done */
            if (uart_irq_tx_complete(dev)) {
                uart_irq_tx_disable(dev);
                tx_busy = false;
//                printk("TX done\n");
            }
        }
    }
}

int main(void)
{
    rpmsg_system_init();
    rpmsg_start_threads();
    send_message_to_linux("UART OPTION1 test");

    uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart1));
    uart_irq_callback_set(uart_dev, uart_isr);

    /* ---- Send 'A' once ---- */
    tx_char = 'A';
    tx_repeat = 1;
    tx_busy = true;

    uart_irq_tx_enable(uart_dev);

    while (tx_busy) {
        k_sleep(K_MSEC(1));
    }
/* ADD GUARANTEE: hardware empty */
while (!uart_irq_tx_complete(uart_dev)) {
    k_sleep(K_MSEC(1));
}

    k_sleep(K_MSEC(500));

    /* ---- Send 'B' five times ---- */
    tx_char = 'B';
    tx_repeat = 5;
    tx_busy = true;

    uart_irq_tx_enable(uart_dev);

    while (tx_busy) {
        k_sleep(K_MSEC(1));
    }

    printk("OPTION1 completed\n");
    return 0;
}

