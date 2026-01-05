#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "rpmesg.h"

LOG_MODULE_REGISTER(app_main, LOG_LEVEL_INF);

#define printk(...) printk_override(__VA_ARGS__)
#define printf(...) printk_override(__VA_ARGS__)

int main(void)
{
    LOG_INF("Starting main app with RPMsg");

    rpmsg_system_init();
    rpmsg_start_threads();

    printk("Hello from Zephyr main app!\n");
    send_message_to_linux("RPMsg up and running");

    while (1) {
        k_sleep(K_SECONDS(2));
        printk("Periodic log to Linux via RPMsg\n");
    }

    return 0;
}

