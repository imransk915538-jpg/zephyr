#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>
#include <string.h>

/* UART device */
static const struct device *uart_dev;

/* TX message (can be any size, e.g. 100 bytes) */
static const uint8_t tx_msg[] =
    "1234567890\r\n";   

/* Software TX state */
static const uint8_t *tx_buf;
static size_t tx_len;
#if 1
/* ---------------- UART ISR ---------------- */
static void uart_isr(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);

    /* Must be first */
    uart_irq_update(dev);

    /* TX interrupt */
    if (uart_irq_tx_ready(dev)) {

//        while (tx_len > 0) {

            int sent = uart_fifo_fill(dev, tx_buf, tx_len);

  //          if (sent <= 0) {
    //            break;   /* FIFO full for now */
      //      }

            /* Update software state */
        //    tx_buf += sent;
            tx_len -= sent;
        }

        /* All data queued into FIFO */
        if (tx_len == 0) {
            uart_irq_tx_disable(dev);
        }
    }
//}
#endif
#if 0
static void uart_isr(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);

    uart_irq_update(dev);

    /* Try at least once */
    if (tx_len > 0) {

        int sent = uart_fifo_fill(dev, tx_buf, tx_len);

        if (sent > 0) {
            tx_buf += sent;
            tx_len -= sent;
        }
    }

//    uart_irq_update(dev);
    /* Now normal TX-ready loop */
    while (uart_irq_tx_ready(dev) && tx_len > 0) {

        int sent = uart_fifo_fill(dev, tx_buf, tx_len);

        if (sent <= 0) {
            break;
        }

        tx_buf += sent;
        tx_len -= sent;
    }

    if (tx_len == 0) {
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

    char ch='a';
//    uart_fifo_fill(uart_dev,(uint8_t *)&ch,1);
    while (1) {

    uart_fifo_fill(uart_dev,(uint8_t *)&ch,1); // kick everytime
        /* ---- TX STATE SETUP ---- */
        tx_buf = tx_msg;              /* pointer to data */
        tx_len = strlen(tx_msg);      /* bytes remaining */

        /* Start transmission */
        uart_irq_tx_enable(uart_dev);

        /* Wait before sending again */
        k_sleep(K_SECONDS(5));
    }
}

