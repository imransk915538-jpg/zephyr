#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include "rpmesg.h"

/* Redirect printk to RPMsg */
#define printk(...) printk_override(__VA_ARGS__)

/* UART device */
static const struct device *uart_dev;

/* TX state */
static char tx_char;
static int tx_repeat;
static volatile bool tx_busy;

/* ---------------------------------------------------- */
/* UART ISR – CORRECT TX MODEL                           */
/* ---------------------------------------------------- */
static void uart_isr(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);

    /* Update IIR cache */
    if (!uart_irq_update(dev)) {
        return;
    }

    /* TX ready event */
    if (uart_irq_tx_ready(dev)) {

        /* Drain FIFO while space is available */
        while (tx_repeat > 0) {

            int sent = uart_fifo_fill(dev, (uint8_t *)&tx_char, 1);
            if (sent == 0) {
                break;  /* FIFO full */
            }

            tx_repeat--;
        }

        /* Transmission REALLY finished */
        if (tx_repeat == 0 && uart_irq_tx_complete(dev)) {
            uart_irq_tx_disable(dev);
            tx_busy = false;
        }
    }
}

/* ---------------------------------------------------- */
/* MAIN                                                  */
/* ---------------------------------------------------- */
int main(void)
{
    /* RPMsg init */
    rpmsg_system_init();
    rpmsg_start_threads();
    send_message_to_linux("UART FINAL TX test started");

    /* Get UART */
    uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart1));
    if (!device_is_ready(uart_dev)) {
        printk("UART not ready\n");
        return 0;
    }

    uart_irq_callback_set(uart_dev, uart_isr);

    /* ------------------------------------------------ */
    /* Send 'A' once                                   */
    /* ------------------------------------------------ */
    tx_char   = 'A';
    tx_repeat = 1;
    tx_busy   = true;

    uart_irq_tx_enable(uart_dev);

    while (tx_busy) {
        k_sleep(K_MSEC(1));
    }

    k_sleep(K_MSEC(500));

    /* ------------------------------------------------ */
    /* Send 'B' five times                              */
    /* ------------------------------------------------ */
    tx_char   = 'B';
    tx_repeat = 5;
    tx_busy   = true;

    uart_irq_tx_enable(uart_dev);

    while (tx_busy) {
        k_sleep(K_MSEC(1));
    }

    printk("UART FINAL TX test completed\n");

    return 0;
}

