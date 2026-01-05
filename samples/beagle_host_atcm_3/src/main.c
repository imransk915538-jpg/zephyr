#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/sys/printk.h>
#include <zephyr/init.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>
 
LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);
 
static void connected(struct bt_conn *conn, uint8_t err)
{
    if (err) {
        printk("Connection failed (err %u)\n", err);
        return;
    }
 
    printk("Connected\n");
 
    /* Request Security Level 2 (Just Works, no MITM) */
    int rc = bt_conn_set_security(conn, BT_SECURITY_L2);
    if (rc) {
        printk("Failed to set security (err %d)\n", rc);
    }
}
 
static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    printk("Disconnected (reason %u)\n", reason);
}
/* 
static void security_changed(struct bt_conn *conn,
                             bt_security_t level,
                             enum bt_security_err err)
{
    if (err) {
        printk("Security failed: level %u, err %d\n", level, err);
    } else {
        printk("Security level changed to %u (pairing successful)\n", level);
    }
}
 */
BT_CONN_CB_DEFINE(conn_callbacks) = {
    .connected = connected,
    .disconnected = disconnected,
  //  .security_changed = security_changed,
};
 
void main(void)
{
    int err;
/*
    // Enable USB CDC ACM
    const struct device *usb_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
    if (usb_enable(NULL) != 0) {
        LOG_ERR("Failed to enable USB");
        return;
    }
 
    // Wait for host to open CDC ACM port /
    LOG_INF("Waiting for host to open USB CDC ACM...");
    while (!device_is_ready(usb_dev)) {
        k_sleep(K_MSEC(100));
    }
    LOG_INF("USB CDC ACM is ready");
*/
/*
    // CRITICAL: Initialize settings subsystem FIRST /
    printk("Initializing settings subsystem...\n");
    err = settings_subsys_init();
    if (err) {
        printk("Settings subsystem init failed (err %d)\n", err);
        return;
    }
    printk("Settings subsystem initialized\n");
 
*/


    printk("Starting Bluetooth...\n");
    err = bt_enable(NULL);
    if (err) {
        printk("Bluetooth init failed (err %d)\n", err);
        return;
    }
   /*
    // Load settings AFTER bt_enable /
    printk("Loading settings...\n");
    err = settings_load();
     if (err) {
        printk("Settings load failed (err %d)\n", err);
        // Don't return - continue anyway
    }
*/
    printk("Bluetooth initialized\n");
 
    const struct bt_le_adv_param *adv_params =
        BT_LE_ADV_PARAM(BT_LE_ADV_OPT_CONNECTABLE | BT_LE_ADV_OPT_ONE_TIME,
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
 
    printk("Advertising started\n");
}


#if 0

#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/device.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>

static const struct device *uart_dev;

void main(void)
{
/*    uart_dev=DEVICE_DT_GET(DT_NODELABEL(uart1));
    if (!uart_dev) {
    printk("uart not ready\n");
        return;
    }*/
//    char ch=0x00;
  // uart_fifo_fill(uart_dev,(uint8_t *)&ch,1);
   // uart_irq_tx_enable(uart_dev);
    int err;
   
//    err = bt_enable(NULL,uart_dev);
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
#endif
