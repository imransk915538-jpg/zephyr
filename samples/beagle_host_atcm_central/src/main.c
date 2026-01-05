#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/bluetooth/hci.h>

#include "rpmesg.h"

/* ================================================== */
/* Configuration                                      */
/* ================================================== */

#define TARGET_DEVICE_NAME "ble"
#define FIXED_PASSKEY      123456

/* ================================================== */
/* Globals                                            */
/* ================================================== */

static struct bt_conn *default_conn;
static bt_addr_le_t target_addr;
static bool device_found_flag;

/* Forward declaration */
static int scan_start(void);

/* ================================================== */
/* Authentication callbacks (FIXED PASSKEY)           */
/* ================================================== */

static void auth_passkey_display(struct bt_conn *conn,
                                 unsigned int passkey)
{
    char addr[BT_ADDR_LE_STR_LEN];

    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

    RPMSG_PRINTK("\n=================================\n");
    RPMSG_PRINTK(" PASSKEY for %s : %06u\n", addr, passkey);
    RPMSG_PRINTK("=================================\n\n");
}

static void auth_passkey_entry(struct bt_conn *conn)
{
    RPMSG_PRINTK("Enter fixed passkey: %06d\n", FIXED_PASSKEY);
}

static void auth_cancel(struct bt_conn *conn)
{
    RPMSG_PRINTK("Pairing cancelled\n");
}

static void pairing_complete(struct bt_conn *conn, bool bonded)
{
    RPMSG_PRINTK("Pairing complete %s\n",
                 bonded ? "(bonded)" : "(not bonded)");
    RPMSG_PRINTK("Security level: %d\n",
                 bt_conn_get_security(conn));
}

static void pairing_failed(struct bt_conn *conn,
                           enum bt_security_err reason)
{
    RPMSG_PRINTK("Pairing failed (reason %d)\n", reason);
}

static struct bt_conn_auth_cb auth_cb = {
    .passkey_display = auth_passkey_display,
    .passkey_entry   = auth_passkey_entry,
    .cancel          = auth_cancel,
};

static struct bt_conn_auth_info_cb auth_info_cb = {
    .pairing_complete = pairing_complete,
    .pairing_failed   = pairing_failed,
};

/* ================================================== */
/* Security changed callback                          */
/* ================================================== */

static void security_changed(struct bt_conn *conn,
                             bt_security_t level,
                             enum bt_security_err err)
{
    if (err) {
        RPMSG_PRINTK("Security failed: level %u err %d\n",
                     level, err);
    } else {
        RPMSG_PRINTK("Security level changed: %u\n", level);
    }
}

/* ================================================== */
/* Connection callbacks                               */
/* ================================================== */

static void connected(struct bt_conn *conn, uint8_t conn_err)
{
    char addr[BT_ADDR_LE_STR_LEN];

    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

    if (conn_err) {
        RPMSG_PRINTK("Failed to connect to %s (err %u)\n",
                     addr, conn_err);
        device_found_flag = false;
        scan_start();
        return;
    }

    default_conn = bt_conn_ref(conn);

    RPMSG_PRINTK("\n=== Connected ===\n");
    RPMSG_PRINTK("Device: %s\n", addr);
    RPMSG_PRINTK("=================\n\n");

    RPMSG_PRINTK("Requesting security level 3 (Passkey)...\n");

    int rc = bt_conn_set_security(conn, BT_SECURITY_L3);
    if (rc) {
        RPMSG_PRINTK("Failed to set security (err %d)\n", rc);
    }
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    char addr[BT_ADDR_LE_STR_LEN];

    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

    RPMSG_PRINTK("\n=== Disconnected ===\n");
    RPMSG_PRINTK("Device: %s\n", addr);
    RPMSG_PRINTK("Reason: 0x%02x\n", reason);

    if (default_conn) {
        bt_conn_unref(default_conn);
        default_conn = NULL;
    }

    device_found_flag = false;
    scan_start();
}

BT_CONN_CB_DEFINE(conn_callbacks) = {
    .connected        = connected,
    .disconnected     = disconnected,
    .security_changed = security_changed,
};

/* ================================================== */
/* Advertisement parsing                              */
/* ================================================== */

static bool check_device_name(struct bt_data *data, void *user_data)
{
    char *name = user_data;
    uint8_t len;

    if (data->type == BT_DATA_NAME_COMPLETE ||
        data->type == BT_DATA_NAME_SHORTENED) {

        len = MIN(data->data_len, 30);
        memcpy(name, data->data, len);
        name[len] = '\0';
        return false;
    }

    return true;
}

/* ================================================== */
/* Device found callback                              */
/* ================================================== */

static void device_found(const bt_addr_le_t *addr, int8_t rssi,
                         uint8_t type, struct net_buf_simple *ad)
{
    char name[31] = {0};
    char addr_str[BT_ADDR_LE_STR_LEN];

    if (device_found_flag) {
        return;
    }

    if (type != BT_GAP_ADV_TYPE_ADV_IND &&
        type != BT_GAP_ADV_TYPE_ADV_DIRECT_IND) {
        return;
    }

    bt_data_parse(ad, check_device_name, name);

    if (strcmp(name, TARGET_DEVICE_NAME) != 0) {
        return;
    }

    bt_addr_le_to_str(addr, addr_str, sizeof(addr_str));

    RPMSG_PRINTK("\n*** Target Device Found ***\n");
    RPMSG_PRINTK("Name : %s\n", TARGET_DEVICE_NAME);
    RPMSG_PRINTK("Addr : %s\n", addr_str);
    RPMSG_PRINTK("RSSI : %d\n", rssi);

    device_found_flag = true;
    bt_le_scan_stop();

    bt_addr_le_copy(&target_addr, addr);

    RPMSG_PRINTK("Connecting...\n");

    int err = bt_conn_le_create(&target_addr,
                               BT_CONN_LE_CREATE_CONN,
                               BT_LE_CONN_PARAM_DEFAULT,
                               &default_conn);
    if (err) {
        RPMSG_PRINTK("Create connection failed (%d)\n", err);
        device_found_flag = false;
        scan_start();
    }
}

/* ================================================== */
/* Scanning                                          */
/* ================================================== */

static int scan_start(void)
{
    struct bt_le_scan_param scan_param = {
        .type     = BT_LE_SCAN_TYPE_ACTIVE,
        .options  = BT_LE_SCAN_OPT_FILTER_DUPLICATE,
        .interval = 0x0050,
        .window   = 0x0030,
    };

    RPMSG_PRINTK("\nScanning for device \"%s\"...\n",
                 TARGET_DEVICE_NAME);

    return bt_le_scan_start(&scan_param, device_found);
}

/* ================================================== */
/* Main                                              */
/* ================================================== */

int main(void)
{
    rpmsg_system_init();
    rpmsg_start_threads();

    RPMSG_PRINTK("\nBLE CENTRAL – FIXED PASSKEY (L3)\n");
    RPMSG_PRINTK("Target Device : %s\n", TARGET_DEVICE_NAME);

    int err = bt_enable(NULL);
    if (err) {
        RPMSG_PRINTK("Bluetooth init failed (%d)\n", err);
        return 0;
    }

    RPMSG_PRINTK("Bluetooth initialized\n");

    /* Set fixed passkey (Zephyr 3.7 compatible) */
    err = bt_passkey_set(FIXED_PASSKEY);
    if (err) {
        RPMSG_PRINTK("Failed to set fixed passkey (%d)\n", err);
    } else {
        RPMSG_PRINTK("Fixed passkey set: %06d\n", FIXED_PASSKEY);
    }

    bt_conn_auth_cb_register(&auth_cb);
    bt_conn_auth_info_cb_register(&auth_info_cb);

    scan_start();

    while (1) {
        k_msleep(1000);
    }
}
     
