#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>

/* ---------------- Globals ---------------- */

static const struct device *uart_dev;

static volatile bool tx_busy;
static volatile bool tx_started;


/* ISR string */
static const uint8_t isr_str[] = "abcde\r\n";

static size_t isr_pos;

/* ---------------- UART ISR ---------------- */

static void uart_isr(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);

    uart_irq_update(dev);

    if (!uart_irq_tx_ready(dev)) {
        return;
    }

    /* Send ISR string */
    while (isr_pos < sizeof(isr_str) - 1) {
        int sent = uart_fifo_fill(dev, &isr_str[isr_pos], 1);
        if (sent == 0) {
            break;
        }
        isr_pos++;
        tx_started = true;
    }

    /* TX done */
    if (tx_started &&
        isr_pos >= sizeof(isr_str) - 1 &&
        uart_irq_tx_complete(dev)) {

        uart_irq_tx_disable(dev);
        tx_busy = false;
        tx_started = false;
    }
}

/* ---------------- MAIN ---------------- */

int main(void)
{
    uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart1));
    if (!device_is_ready(uart_dev)) {
        return 0;
    }

    char ch='z';
        int sent = uart_fifo_fill(uart_dev, (uint8_t *)&ch, 1);
    uart_irq_callback_set(uart_dev, uart_isr);

    tx_busy = true;
    tx_started = false;
    isr_pos = 0;

    /* Enable TX interrupt */
    uart_irq_tx_enable(uart_dev);


    while (tx_busy) {
        k_sleep(K_MSEC(1));
    }

    return 0;
}

