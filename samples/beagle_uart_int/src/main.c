#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/logging/log.h>
#include "rpmesg.h"

LOG_MODULE_REGISTER(app_main, LOG_LEVEL_INF);

#define printk(...) printk_override(__VA_ARGS__)
#define printf(...) printk_override(__VA_ARGS__)

static const struct device *uart_dev;

/* TX message */
static const uint8_t tx_msg[] =
    "1234567890"
    "1234567890"
    "1234567890"
    "1234567890"
    "1234567890"
    "1234567890"
    "1234567890"
    "1234567890"
    "1234567890"
    "1234567890\r\n";

/* TX state */
static const uint8_t *tx_buf;
static size_t tx_len;
static volatile bool tx_busy;

/* ---------------- UART ISR ---------------- */
static void uart_isr(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);

    if (!uart_irq_update(dev)) {
        return;
    }

    if (uart_irq_tx_ready(dev)) {

        while (tx_len > 0) {
            int sent = uart_fifo_fill(dev, tx_buf, tx_len);
            if (sent <= 0) {
                break;
            }
            tx_buf += sent;
            tx_len -= sent;
        }

        if (tx_len == 0) {
            uart_irq_tx_disable(dev);
            tx_busy = false;
            printk("UART TX done\n");
        }
    }
}

/* ---------------- MAIN ---------------- */
int main(void)
{
    rpmsg_system_init();
    rpmsg_start_threads();
    send_message_to_linux("RPMsg up and running");

    uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart1));
    if (!device_is_ready(uart_dev)) {
        printk("UART1 not ready\n");
        return 0;
    }

    uart_irq_callback_set(uart_dev, uart_isr);

    while (1) {

        if (!tx_busy) {
            tx_busy = true;

            tx_buf = tx_msg;
            tx_len = strlen(tx_msg);

            /* Prime FIFO before enabling TX IRQ */
            int sent = uart_fifo_fill(uart_dev, tx_buf, tx_len);
            tx_buf += sent;
            tx_len -= sent;

            uart_irq_tx_enable(uart_dev);

            printk("UART TX started (%d bytes)\n", strlen(tx_msg));
        }

        k_sleep(K_MSEC(100));
    }
}

