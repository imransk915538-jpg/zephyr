#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "rpmesg.h"
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/device.h>



static const struct device *uart_dev;

/* TX test state */
static uint8_t tx_char;
static int tx_count;

/* UART ISR */
/*static void uart_isr(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);
    uart_irq_update(dev);
    if (uart_irq_tx_ready(dev)) {
    uart_fifo_fill(dev, &tx_char, 1);
        uart_irq_tx_disable(dev);
    }

}*/
int main(void)
{
    rpmsg_start_threads();
    send_message_to_linux("RPMsg up and running");

/*    uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart1));

    if (!device_is_ready(uart_dev)) {
        printk("UART not ready\n");
        return 0;
    }
    uart_irq_callback_set(uart_dev, uart_isr);
      //  tx_char = 'A';    first byte */
   //     tx_count = 0;
     //   printk("\nTX enable\n");
       // uart_irq_tx_enable(uart_dev);

	int err = bt_enable(NULL);
    if (err) {
        printk("Bluetooth Host init failed (err %d)\n", err);
        return;
    }

    printk("Bluetooth Host initialized. Starting advertising...\n");

    struct bt_le_adv_param adv_params = BT_LE_ADV_PARAM_INIT(
            BT_LE_ADV_OPT_CONNECTABLE,
            BT_GAP_ADV_FAST_INT_MIN_2,
            BT_GAP_ADV_FAST_INT_MAX_2,
            NULL
    );

    const struct bt_data ad[] = {
        BT_DATA_BYTES(BT_DATA_FLAGS,(BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),BT_DATA(BT_DATA_NAME_COMPLETE, "My_esp32c3__", 13),
    };
    err = bt_le_adv_start(&adv_params,ad, ARRAY_SIZE(ad),NULL, 0);
    if (err) {
        printk("Advertising failed to start (err %d)\n", err);
        return;
    }
    printk("Advertising started! You should see 'My_esp32c3__' on your phone.\n");
}

