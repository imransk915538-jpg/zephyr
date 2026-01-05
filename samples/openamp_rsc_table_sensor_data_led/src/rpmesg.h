#ifndef RPMSG_INTERFACE_H_
#define RPMSG_INTERFACE_H_

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <openamp/open_amp.h>

#ifdef __cplusplus
extern "C" {
#endif

int rpmsg_system_init(void);
void rpmsg_start_threads(void);
void send_message_to_linux(const char *msg);
void update_sensor_value(int v);
void send_sensor_value_to_linux(void);
void rpmsg_wait_until_ready(void);

//extern struct k_thread thread_mng_data;
//extern struct k_thread thread_rp_client_data;

//extern K_THREAD_STACK_DEFINE(thread_mng_stack, 1024);
//extern K_THREAD_STACK_DEFINE(thread_rp_client_stack, 1024);

#ifdef __cplusplus
}
#endif

#endif /* RPMSG_INTERFACE_H_ */

