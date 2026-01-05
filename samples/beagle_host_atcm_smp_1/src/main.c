#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/device.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include "rpmesg.h"
static const struct device *uart_dev;

/* Minimal auth callbacks: only cancel. This advertises NoInputNoOutput */
static void auth_cancel(struct bt_conn *conn)
{
        RPMSG_PRINTK("Pairing cancelled\n");
}

static void pairing_complete(struct bt_conn *conn, bool bonded)
{
        RPMSG_PRINTK("Pairing complete %s\n", bonded ? "(bonded)" : "(not bonded)");
}

static void pairing_failed(struct bt_conn *conn, enum bt_security_err reason)
{
        RPMSG_PRINTK("Pairing failed (%d)\n", reason);
}

/* Register only cancel: don't register passkey_display/entry */
static struct bt_conn_auth_cb auth_cb = {
        .cancel = auth_cancel,
};

static struct bt_conn_auth_info_cb auth_info_cb = {
        .pairing_complete = pairing_complete,
        .pairing_failed = pairing_failed,
};

static void connected(struct bt_conn *conn, uint8_t err)
{
        if (err) {
              RPMSG_PRINTK("Connection failed: err 0x%02x\n", err);
                return;
        }
        RPMSG_PRINTK("Connected\n");

        /* Request security: Just Works will be used if IO capabilities are NoInputNoOutput */
        int rc = bt_conn_set_security(conn, BT_SECURITY_L2);
        if (rc) {
            RPMSG_PRINTK("bt_conn_set_security failed: %d\n", rc);
        } else {
              RPMSG_PRINTK("Security requested: L2\n");
        }
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
      RPMSG_PRINTK("Disconnected reason 0x%02x\n", reason);
}

BT_CONN_CB_DEFINE(conn_cb) = {
        .connected = connected,
        .disconnected = disconnected,
};

void main(void)
{
    rpmsg_system_init();
      rpmsg_start_threads();
  //  char ch=0x00;
//    uart_fifo_fill(uart_dev,(uint8_t *)&ch,1);
//    uart_irq_tx_enable(uart_dev);
    int err;
   
    //err = bt_enable(NULL,uart_dev);
    err = bt_enable(NULL);

    if (err) {
    //printk("Bluetooth init failed (err %d)", err);
    RPMSG_PRINTK("Bluetooth init failed (err %d)", err);
        return;
    }
    bt_conn_auth_info_cb_register(&auth_info_cb);
    const struct bt_le_adv_param *adv_params =
        BT_LE_ADV_PARAM(BT_LE_ADV_OPT_CONN,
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
        RPMSG_PRINTK("Advertising failed to start (err %d)\n", err);
        return;
    }
  RPMSG_PRINTK("Advertisement started\n");
}
