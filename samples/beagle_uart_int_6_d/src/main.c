#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>

/* ---------------- Globals ---------------- */

static const struct device *uart_dev;

static volatile bool tx_busy;
static volatile bool tx_started;

static const uint8_t *tx_buf;
static size_t tx_len;
static size_t tx_pos;

/* ---------------- UART ISR ---------------- */

static void uart_isr(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);

    uart_irq_update(dev);

    /* TX FIFO has space */
    if (uart_irq_tx_ready(dev)) {

        /* Fill FIFO as much as possible */
        while (tx_pos < tx_len) {
            int sent = uart_fifo_fill(dev, &tx_buf[tx_pos], 1);
            if (sent == 0) {
                break;  /* FIFO full */
            }
            tx_pos += sent;
            tx_started = true;
        }

        /* Transmission fully queued and shift register empty */
        if (tx_started &&
            tx_pos >= tx_len &&
            uart_irq_tx_complete(dev)) {

            uart_irq_tx_disable(dev);
            tx_busy = false;
            tx_started = false;
        }
    }
}

/* ---------------- MAIN ---------------- */

int main(void)
{
    static const uint8_t msg[] = "Abbbbb\r\n";

    uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart1));
    if (!device_is_ready(uart_dev)) {
        return 0;
    }

    uart_irq_callback_set(uart_dev, uart_isr);

    /* Prepare TX state */
    tx_buf = msg;
    tx_len = sizeof(msg) - 1;
    tx_pos = 0;
    tx_busy = true;
    tx_started = false;

    /* Enable TX interrupt */
    uart_irq_tx_enable(uart_dev);

    /* -------- MANDATORY KICK-START -------- */
    uart_fifo_fill(uart_dev, &tx_buf[tx_pos], 1);
    tx_pos++;
    tx_started = true;

    /* Wait for TX to complete */
    while (tx_busy) {
        k_sleep(K_MSEC(1));
    }

    return 0;
}

