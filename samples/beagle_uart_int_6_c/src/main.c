#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>


static const struct device *uart_dev;

/* TX state */
static char tx_char;
static char tx_char_1;
static int tx_repeat;
static volatile bool tx_busy;
static volatile bool tx_started;

/* ---------------- UART ISR ---------------- */
static void uart_isr(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);

    uart_irq_update(dev);

    if (!uart_irq_tx_ready(dev)) {
        return;
    }

    /* Push data while FIFO can accept it */
    if (tx_repeat > 0) {
	tx_char_1='b';
        uart_fifo_fill(dev, (uint8_t *)&tx_char_1, 1);
        tx_repeat--;
        tx_started = true;
        return;
    }

    /* Disable TX only after shift register is empty */
    if (tx_started && uart_irq_tx_complete(dev)) {
        uart_irq_tx_disable(dev);
        tx_busy = false;
        tx_started = false;
    }
}

/* ---------------- MAIN ---------------- */
int main(void)
{

    uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart1));
    uart_irq_callback_set(uart_dev, uart_isr);

    /* -------- Send 'A' once -------- */
    tx_char = 'A';
    tx_repeat = 1;
    tx_busy = true;
    tx_started = false;

    uart_irq_tx_enable(uart_dev);

    /* Mandatory kick-start */
//  uart_fifo_fill(uart_dev, (uint8_t *)&tx_char, 1);
   // tx_repeat--;
   // tx_started = true;

    while (tx_busy) {
        k_sleep(K_MSEC(1));
    }
/*
    k_sleep(K_MSEC(500));
*/
    /* -------- Send 'B' five times -------- 
    tx_char = 'B';
    tx_repeat = 5;
    tx_busy = true;
    tx_started = false;

    uart_irq_tx_enable(uart_dev);

    uart_fifo_fill(uart_dev, (uint8_t *)&tx_char, 1);
    tx_repeat--;
    tx_started = true;

    while (tx_busy) {
        k_sleep(K_MSEC(1));
    }
*/
    return 0;
}

