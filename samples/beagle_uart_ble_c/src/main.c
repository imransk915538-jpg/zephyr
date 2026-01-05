#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
//#include "rpmesg.h"
#include<zephyr/drivers/uart.h>

LOG_MODULE_REGISTER(app_main, LOG_LEVEL_INF);

//#define printk(...) printk_override(__VA_ARGS__)
//#define printf(...) printk_override(__VA_ARGS__)
#define HW_UART_DEVICE DT_NODELABEL(uart1)

#define RX_BUF_SIZE 256

/* ---------------- HCI Commands ---------------- */

static const uint8_t hci_reset[] = {
    0x01, 0x03, 0x0C, 0x00
};

static const uint8_t hci_set_adv_param[] = {
    0x01, 0x06, 0x20, 0x0F,
    0x00, 0x01,
    0x00, 0x01,
    0x00,
    0x00,
    0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x07,
    0x00
};

static const uint8_t hci_set_adv_data[] = {
    0x01, 0x08, 0x20, 0x20,
    0x02, 0x01, 0x06,
    0x03, 0x03, 0xAA, 0xFE,
    0x08, 0x09, 'p','i','c','o','b','l','e',
    0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00
};

static const uint8_t hci_adv_enable[] = {
    0x01, 0x0A, 0x20, 0x01, 0x01
};

/* ---------------- UART State ---------------- */

static const struct device *uart_dev;

/* TX state */
static const uint8_t *tx_buf;
static size_t tx_len;
static size_t tx_pos;

/* RX buffer */
static uint8_t rx_buf[RX_BUF_SIZE];
static volatile size_t rx_len;

/* ---------------- UART ISR ---------------- */

static void uart_isr(const struct device *dev, void *user_data)
{
    uart_irq_update(dev);

    /* RX interrupt */
    if (uart_irq_rx_ready(dev)) {
        uint8_t c;
        while (uart_fifo_read(dev, &c, 1)) {
            if (rx_len < RX_BUF_SIZE) {
                rx_buf[rx_len++] = c;
            }
        }
    }

    /* TX interrupt */
    if (uart_irq_tx_ready(dev)) {
        while (tx_pos < tx_len) {
            if (!uart_fifo_fill(dev, &tx_buf[tx_pos], 1)) {
                break;
            }
            tx_pos++;
        }

        if (tx_pos >= tx_len) {
            uart_irq_tx_disable(dev);
        }
    }
}

/* ---------------- HCI TX API ---------------- */

static void send_hci_cmd(const uint8_t *cmd, size_t len)
{
    tx_buf = cmd;
    tx_len = len;
    tx_pos = 0;

    uart_irq_tx_enable(uart_dev);
}

/* ---------------- RX Dump ---------------- */

static void dump_rx(void)
{
    if (rx_len == 0) {
        return;
    }

  /*  printk("HCI EVT (%d bytes): ", rx_len);
    for (size_t i = 0; i < rx_len; i++) {
        printk("%02X ", rx_buf[i]);
    }
    printk("\n");
*/
    rx_len = 0;
}

int main(void)
{

//    rpmsg_system_init();
  //  rpmsg_start_threads();

  //  printk("Hello from Zephyr main app!\n");
  //  send_message_to_linux("RPMsg up and running");

uart_dev = DEVICE_DT_GET(HW_UART_DEVICE);

    if (!device_is_ready(uart_dev)) {
        printk("UART not ready\n");
        return;
    }

    /* Register ISR */
    uart_irq_callback_user_data_set(uart_dev, uart_isr, NULL);

    /* Enable RX IRQ permanently */
    uart_irq_rx_enable(uart_dev);

   // printk("HCI UART IRQ example (NO RTS/CTS)\n");

    send_hci_cmd(hci_reset, sizeof(hci_reset));
    k_sleep(K_MSEC(200));
    dump_rx();

    send_hci_cmd(hci_set_adv_param, sizeof(hci_set_adv_param));
    k_sleep(K_MSEC(300));
    dump_rx();

    send_hci_cmd(hci_set_adv_data, sizeof(hci_set_adv_data));
    k_sleep(K_MSEC(300));
    dump_rx();

    send_hci_cmd(hci_adv_enable, sizeof(hci_adv_enable));
    k_sleep(K_MSEC(300));
    dump_rx();

   // printk("Advertising should be active\n");

    while (1) {
        dump_rx();
        k_sleep(K_SECONDS(1));
    }
    return 0;
}

