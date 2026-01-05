#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/device.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
//void bt_uart_isr(const struct device *uart, void *user_data);
static const struct device *uart_dev;
#if 1
static void uart_isr(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);
    /* Must be first */
    uart_irq_update(dev);
    /* TX interrupt */
    if (uart_irq_tx_ready(dev)) {
	uint8_t ch='q';
	uart_fifo_fill(dev,&ch,1);
            //uart_irq_tx_disable(dev);
        }
            uart_irq_tx_disable(dev);
    }
#endif
void main(void)
{
    uart_dev=DEVICE_DT_GET(DT_NODELABEL(uart1));
    if (!uart_dev) {
    printk("uart not ready\n");
        return;
    }
//uart_irq_callback_set(uart_dev, bt_uart_isr);
uart_irq_callback_set(uart_dev, uart_isr);
    char ch=0x00;
   uart_fifo_fill(uart_dev,(uint8_t *)&ch,1);
    uart_irq_tx_enable(uart_dev);
    int err;
   
   // err = bt_enable(NULL,uart_dev);
    err = bt_enable(NULL);
    if (err) {
    printk("Bluetooth init failed (err %d)", err);
        return;
    }
    const struct bt_le_adv_param *adv_params =
        BT_LE_ADV_PARAM(BT_LE_ADV_OPT_SCANNABLE,
                        BT_GAP_ADV_FAST_INT_MIN_2,
                        BT_GAP_ADV_FAST_INT_MAX_2,
                        NULL);

    const struct bt_data ad[] = {
        BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
        BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME,
                sizeof(CONFIG_BT_DEVICE_NAME) - 1),
    };

    err = bt_le_adv_start(adv_params, ad, ARRAY_SIZE(ad), NULL, 0);
    if (err) {
        printk("Advertising failed to start (err %d)\n", err);
        return;
    }
   printk("Advertisement started\n");
}
