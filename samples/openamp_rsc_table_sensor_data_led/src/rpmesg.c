/*
 * Copyright (c) 2020, STMICROELECTRONICS
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "rpmesg.h"
#include "gpio_ctrl.h"
/* --- your full code from main_remote.c starting here --- */

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <zephyr/drivers/ipm.h>
#include <metal/sys.h>
#include <metal/io.h>
#include <resource_table.h>

LOG_MODULE_REGISTER(openamp_rsc_table, LOG_LEVEL_INF);

#define SHM_DEVICE_NAME "shm"

#if !DT_HAS_CHOSEN(zephyr_ipc_shm)
#error "Sample requires definition of shared memory for rpmsg"
#endif

#define SHM_NODE                DT_CHOSEN(zephyr_ipc_shm)
#define SHM_START_ADDR          DT_REG_ADDR(SHM_NODE)
#define SHM_SIZE                DT_REG_SIZE(SHM_NODE)
#define APP_TASK_STACK_SIZE     (1024)
static int sensor_value = 0;

K_THREAD_STACK_DEFINE(thread_mng_stack, APP_TASK_STACK_SIZE);
K_THREAD_STACK_DEFINE(thread_rp_client_stack, APP_TASK_STACK_SIZE);

struct k_thread thread_mng_data;
struct k_thread thread_rp_client_data;

static const struct device *const ipm_handle =
        DEVICE_DT_GET(DT_CHOSEN(zephyr_ipc));

static metal_phys_addr_t shm_physmap = SHM_START_ADDR;
static metal_phys_addr_t rsc_tab_physmap;

static struct metal_io_region shm_io_data;
static struct metal_io_region rsc_io_data;

struct rpmsg_rcv_msg {
        void *data;
        size_t len;
};

static struct metal_io_region *shm_io = &shm_io_data;
static struct metal_io_region *rsc_io = &rsc_io_data;
static struct rpmsg_virtio_device rvdev;
static struct fw_resource_table *rsc_table;
static struct rpmsg_device *rpdev;

static char rx_sc_msg[20];
static struct rpmsg_endpoint sc_ept;
static struct rpmsg_rcv_msg sc_msg = {.data = rx_sc_msg};

static K_SEM_DEFINE(data_sem, 0, 1);
static K_SEM_DEFINE(data_sc_sem, 0, 1);
static K_SEM_DEFINE(sc_ept_ready_sem, 0, 1);

char reply[1024];
void update_sensor_value(int v)
{
    sensor_value = v;
}
void rpmsg_wait_until_ready(void)
{
    k_sem_take(&sc_ept_ready_sem, K_FOREVER);
    k_sem_give(&sc_ept_ready_sem);
}

void send_sensor_value_to_linux(void)
{
    k_sem_take(&sc_ept_ready_sem, K_FOREVER);

    if (sc_ept.addr != RPMSG_ADDR_ANY) {
        rpmsg_send(&sc_ept, &sensor_value, sizeof(sensor_value));
    }

    k_sem_give(&sc_ept_ready_sem);
}
/*
void send_sensor_value_to_linux(void)
{
    k_sem_take(&sc_ept_ready_sem, K_FOREVER);

    if (sc_ept.addr != RPMSG_ADDR_ANY) {
        rpmsg_send(&sc_ept, &sensor_value, sizeof(sensor_value));
    }

    k_sem_give(&sc_ept_ready_sem);
}
*/
/* --- all your existing functions from here --- */
/* platform_ipm_callback(), rpmsg_recv_cs_callback(), receive_message(),
   new_service_cb(), mailbox_notify(), platform_init(), rproc_init(), cleanup_system(),
   platform_create_rpmsg_vdev(), app_rpmsg_client_sample(), rpmsg_mng_task(),
   send_message_to_linux(), printk_override() — keep exactly as they are.
*/
/* IPM callback for mailbox notification */
static void platform_ipm_callback(const struct device *dev, void *context,
                                  uint32_t id, volatile void *data)
{
        LOG_DBG("msg received from mb %d: data: 0x%08x, size: %d",
                id, *((uint32_t *)data), 4);
        k_sem_give(&data_sem);
}

/* RPMsg callback for sample client messages */
static int rpmsg_recv_cs_callback(struct rpmsg_endpoint *ept, void *data,
                                  size_t len, uint32_t src, void *priv)
{
size_t copy_len = MIN(len, sizeof(rx_sc_msg));
        memcpy(sc_msg.data, data, copy_len);
        sc_msg.len = copy_len;
        k_sem_give(&data_sc_sem);
//size_t copy_len = MIN(len, sizeof(rx_sc_msg));
if (len >= 6 && !memcmp(data, "LED_ON", 6)) {
        led_on();
    } 
    else if (len >= 7 && !memcmp(data, "LED_OFF", 7)) {
        led_off();
    }

        return RPMSG_SUCCESS;
}

static void receive_message(unsigned char **msg, unsigned int *len)
{
        int status = k_sem_take(&data_sem, K_FOREVER);
        if (status == 0) {
                rproc_virtio_notified(rvdev.vdev, VRING1_ID);
        }
}

static void new_service_cb(struct rpmsg_device *rdev, const char *name,
                           uint32_t src)
{
        LOG_ERR("%s: unexpected ns service receive for name %s",
                __func__, name);
}

int mailbox_notify(struct remoteproc *rproc, uint32_t id)
{
        ARG_UNUSED(rproc);
        LOG_DBG("msg to send to host with id: %d", id);
        ipm_send(ipm_handle, 0, id, &id, 4);
        return 0;
}

int platform_init(void)
{
        int rsc_size;
        struct metal_init_params metal_params = METAL_INIT_DEFAULTS;
        int status;

        status = metal_init(&metal_params);
        if (status) {
                LOG_ERR("metal_init: failed: %d", status);
                return -1;
        }

        /* Shared memory */
        metal_io_init(shm_io, (void *)SHM_START_ADDR, &shm_physmap,
                      SHM_SIZE, -1, 0, NULL);

        /* Resource table */
        rsc_table_get(&rsc_table, &rsc_size);
        rsc_tab_physmap = (uintptr_t)rsc_table;
        metal_io_init(rsc_io, rsc_table, &rsc_tab_physmap, rsc_size, -1, 0, NULL);

        /* IPM setup */
        if (!device_is_ready(ipm_handle)) {
                LOG_ERR("IPM device is not ready");
                return -1;
        }

        ipm_register_callback(ipm_handle, platform_ipm_callback, NULL);
        status = ipm_set_enabled(ipm_handle, 1);
        if (status) {
                LOG_ERR("ipm_set_enabled failed");
                return -1;
        }

        return 0;
}

static struct remoteproc *
rproc_init(struct remoteproc *rproc, const struct remoteproc_ops *ops, void *arg)
{
        rproc->priv = arg;
        rproc->ops = ops;
        return rproc;
}

const struct remoteproc_ops rproc_ops = {
        .init = rproc_init,
        .notify = mailbox_notify,
};

static struct remoteproc rproc_inst;

static void cleanup_system(void)
{
        ipm_set_enabled(ipm_handle, 0);
        rpmsg_deinit_vdev(&rvdev);
        metal_finish();
}

struct rpmsg_device *
platform_create_rpmsg_vdev(unsigned int vdev_index, unsigned int role,
                           void (*rst_cb)(struct virtio_device *vdev),
                           rpmsg_ns_bind_cb ns_cb)
{
        struct remoteproc_mem *mem;
        struct virtio_device *vdev;
        int rsc_size;
        int ret;

        if (!remoteproc_init(&rproc_inst, &rproc_ops, NULL))
                return NULL;

        rsc_table_get(&rsc_table, &rsc_size);
        rsc_tab_physmap = (uintptr_t)rsc_table;
        rproc_inst.rsc_io = rsc_io;

        mem = metal_allocate_memory(sizeof(*mem));
        if (!mem) return NULL;
        remoteproc_init_mem(mem, NULL, rsc_tab_physmap, rsc_tab_physmap, rsc_size, rsc_io);
        remoteproc_add_mem(&rproc_inst, mem);

        mem = metal_allocate_memory(sizeof(*mem));
        if (!mem) return NULL;
        remoteproc_init_mem(mem, NULL, shm_physmap, shm_physmap, SHM_SIZE, shm_io);
        remoteproc_add_mem(&rproc_inst, mem);

        ret = remoteproc_set_rsc_table(&rproc_inst, (struct resource_table *)rsc_table, rsc_size);
        if (ret) return NULL;

        vdev = remoteproc_create_virtio(&rproc_inst, vdev_index, role, rst_cb);
        if (!vdev) return NULL;

        ret = rpmsg_init_vdev(&rvdev, vdev, ns_cb, shm_io, NULL);
        if (ret) return NULL;

        return rpmsg_virtio_get_rpmsg_device(&rvdev);
}

void app_rpmsg_client_sample(void *arg1, void *arg2, void *arg3)
{
        ARG_UNUSED(arg1); ARG_UNUSED(arg2); ARG_UNUSED(arg3);
        unsigned int msg_cnt = 0;
        int ret = 0;
        k_sem_take(&data_sc_sem, K_FOREVER);
        LOG_INF("OpenAMP[remote] Linux sample client responder started");

        /* Create RPMsg endpoint */
        ret = rpmsg_create_ept(&sc_ept, rpdev, "rpmsg-client-sample",
                               RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,
                               rpmsg_recv_cs_callback, NULL);
        if (ret) {
                LOG_ERR("Could not create endpoint: %d", ret);
                return;
        }

        /* Signal that the endpoint is ready for sending messages */
  //      k_sem_give(&sc_ept_ready_sem);

/*        strcpy(reply, "imran");

        while (1) {
                k_sem_take(&data_sc_sem, K_FOREVER);
                msg_cnt++;
                LOG_INF("incoming msg %d: %.*s", msg_cnt, sc_msg.len, (char *)sc_msg.data);
                rpmsg_send(&sc_ept, reply, strlen(reply));
                if(msg_cnt == 1)
        k_sem_give(&sc_ept_ready_sem);
        }
*/
/* Signal endpoint ready immediately */
k_sem_give(&sc_ept_ready_sem);

/* Do NOT send any reply */
while (1) {
    k_sleep(K_FOREVER);
}


        rpmsg_destroy_ept(&sc_ept);
        LOG_INF("OpenAMP Linux sample client responder ended");
}

void rpmsg_mng_task(void *arg1, void *arg2, void *arg3)
{
        ARG_UNUSED(arg1); ARG_UNUSED(arg2); ARG_UNUSED(arg3);

        unsigned char *msg;
        unsigned int len;
        int ret = 0;

        LOG_INF("OpenAMP[remote] Linux responder demo started");

        ret = platform_init();
        if (ret) {
                LOG_ERR("Failed to initialize platform");
                return;
        }

        rpdev = platform_create_rpmsg_vdev(0, VIRTIO_DEV_DEVICE, NULL, new_service_cb);
        if (!rpdev) {
                LOG_ERR("Failed to create rpmsg virtio device");
                return;
        }

        k_sem_give(&data_sc_sem);

        while (1) {
                receive_message(&msg, &len);
        }

        cleanup_system();
        LOG_INF("OpenAMP demo ended");
}

/* Send message to Linux from anywhere
void send_message_to_linux(const char *msg)
{
    // Wait until the endpoint is ready
    k_sem_take(&sc_ept_ready_sem, K_FOREVER);
    k_sem_give(&sc_ept_ready_sem); // allow future calls

    if (sc_ept.addr != RPMSG_ADDR_ANY) {
        rpmsg_send(&sc_ept, msg, strlen(msg));
    }
}
void send_message_to_linux(const char *msg)
{
    // Wait until the endpoint is ready
    k_sem_take(&sc_ept_ready_sem, K_FOREVER);
   // k_sem_give(&sc_ept_ready_sem); // allow future calls

    if (sc_ept.addr != RPMSG_ADDR_ANY) {
        int ret = rpmsg_send(&sc_ept, msg, strlen(msg));
        if (ret) {
            LOG_INF("Sent message to Linux: %s", msg);
            //LOG_ERR("Failed to send message to Linux: %d", ret);
        } else {
            LOG_INF("Sent message to Linux: %s", msg);
            //LOG_ERR("Failed to send message to Linux: %d", ret);
        }
    }
    k_sem_give(&sc_ept_ready_sem); // allow future calls
}*/
#if 0
#include <stdarg.h>

int printk_override(const char *fmt, ...)
{
    char buffer[256];
    va_list args;
    int len;

    va_start(args, fmt);
    len = vsnprintk(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    /* Send the message to Linux via RPMsg */
    send_message_to_linux(buffer);

    /* Also print locally (optional) */
    LOG_INF("%s", buffer);

    return len;
}
#endif
/* ... paste ALL your working code here, unchanged except removing main() ... */

/* --- Add wrappers for main.c --- */

int rpmsg_system_init(void)
{
    LOG_INF("RPMsg system init complete");
    return 0;
}

void rpmsg_start_threads(void)
{
    k_thread_create(&thread_mng_data, thread_mng_stack, APP_TASK_STACK_SIZE,
                    rpmsg_mng_task, NULL, NULL, NULL,
                    K_PRIO_COOP(8), 0, K_NO_WAIT);

    k_thread_create(&thread_rp_client_data, thread_rp_client_stack, APP_TASK_STACK_SIZE,
                    app_rpmsg_client_sample, NULL, NULL, NULL,
                    K_PRIO_COOP(7), 0, K_NO_WAIT);
}
