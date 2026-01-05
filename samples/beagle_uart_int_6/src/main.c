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

        while (tx_repeat > 0) {
            int sent = uart_fifo_fill(dev, (uint8_t *)&tx_char, 1);
            if (sent == 0) {
                break;
            }
            tx_repeat--;
        }

        if (tx_repeat == 0 && uart_irq_tx_complete(dev)) {
            uart_irq_tx_disable(dev);
            tx_busy = false;
        }
    }
}

static void send_char_blocking(char c, int count)
{
    tx_char = c;
    tx_repeat = count;
    tx_busy = true;

    /* 🔴 PRIME FIFO (MANDATORY) */
    int sent = uart_fifo_fill(uart_dev, (uint8_t *)&tx_char, 1);
    if (sent > 0) {
        tx_repeat--;
    }

    uart_irq_tx_enable(uart_dev);

    while (tx_busy) {
        k_sleep(K_MSEC(1));
    }

    /* 🔴 WAIT FOR HARDWARE SHIFT REGISTER */
    while (!uart_irq_tx_complete(uart_dev)) {
        k_sleep(K_MSEC(1));
    }
}

int main(void)
{
    rpmsg_system_init();
    rpmsg_start_threads();
    send_message_to_linux("UART FINAL FIX test");

    uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart1));
    uart_irq_callback_set(uart_dev, uart_isr);

    /* ---- Send 'A' once ---- */
    send_char_blocking('A', 1);

    k_sleep(K_MSEC(200));

    /* ---- Send 'B' five times ---- */
    send_char_blocking('B', 5);

    printk("UART transmission done\n");
    return 0;
}

