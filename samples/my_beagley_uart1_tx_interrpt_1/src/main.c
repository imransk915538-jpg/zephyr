#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>
#include <string.h>

/* UART device */
static const struct device *uart_dev;

#if 1
static void uart_isr(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);

    uart_irq_update(dev);

    /* Try at least once */
        int sent = uart_fifo_fill(dev, tx_buf, tx_len);


        uart_irq_tx_disable(dev);
    }
}
#endif
/* ---------------- MAIN ---------------- */
int main(void)
{
    uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart1));
    if (!device_is_ready(uart_dev)) {
        printk("UART not ready\n");
        return 0;
    }

    uart_irq_callback_set(uart_dev, uart_isr);

    while (1) {

        /* ---- TX STATE SETUP ---- */

        /* Start transmission */
        uart_irq_tx_enable(uart_dev);

        /* Wait before sending again */
        k_sleep(K_SECONDS(5));
    }
}

