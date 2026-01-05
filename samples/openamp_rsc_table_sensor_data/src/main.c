#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "rpmesg.h"

LOG_MODULE_REGISTER(app_main, LOG_LEVEL_INF);

//#define printk(...) printk_override(__VA_ARGS__)
//#define printf(...) printk_override(__VA_ARGS__)

int main(void)
{
int local_value = 0;

    rpmsg_system_init();
    rpmsg_start_threads();
rpmsg_wait_until_ready();
    while (1) {
        local_value++;
        update_sensor_value(local_value);
        send_sensor_value_to_linux();
        k_sleep(K_SECONDS(2));
    }

    return 0;

}

